#include "reduce/render.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <format>
#include <ostream>
#include <print>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

#include "dm/instance.h"
#include "reduce/layout.h"
#include "reduce/reduction.h"
#include "sat/formula.h"
#include "terminal/style.h"

namespace reduce {

namespace {

using terminal::Style;
using terminal::Styled;
using terminal::Tone;

/** Column limit for rows that can wrap between items. */
constexpr std::size_t kWidth = 100;

/**
 * Formats labels from 0-based API indices. Displayed indices start at 1.
 */
class Symbols {
 public:
  explicit Symbols(const Style& style) : style_(style) {}

  [[nodiscard]] std::string Index(std::uint64_t index) const {
    std::string text = std::to_string(index + 1);
    if (!style_.unicode()) return text;
    std::string subscript;
    for (const char digit : text) {
      subscript += std::array<std::string_view, 10>{
          "₀",
          "₁",
          "₂",
          "₃",
          "₄",
          "₅",
          "₆",
          "₇",
          "₈",
          "₉"
      }[static_cast<std::size_t>(digit - '0')];
    }
    return subscript;
  }

  /** Returns the set subscript for `s1`, `s2`, `g1`, or `g2`. */
  [[nodiscard]] std::string_view Set(bool first) const {
    if (style_.unicode()) return first ? "₁" : "₂";
    return first ? "1" : "2";
  }

  [[nodiscard]] Styled Variable(std::uint32_t i) const {
    return style_.Span(Tone::kStrong, "u" + Index(i));
  }

  [[nodiscard]] std::string Literal(sat::Literal literal) const {
    const std::uint32_t i = std::to_underlying(literal.variable());
    return std::format("{}{}", Tip(literal.negated()), Index(i));
  }

  [[nodiscard]] std::string_view Or() const {
    return style_.unicode() ? " ∨ " : " v ";
  }

  [[nodiscard]] Styled Clause(std::uint32_t j) const {
    return style_.Span(Tone::kStrong, "c" + Index(j));
  }

  [[nodiscard]] Styled Gadget(std::uint32_t i, bool value) const {
    const std::string_view mark =
        style_.unicode() ? (value ? "ᵗ" : "ᶠ") : (value ? "^t" : "^f");
    return style_.Span(Tone::kStrong, std::format("T{}{}", Index(i), mark));
  }

 protected:
  /** Uses `u` for a positive literal and `ū` or `~u` for its negation. */
  [[nodiscard]] std::string_view Tip(bool negated) const {
    if (!negated) return "u";
    return style_.unicode() ? "ū" : "~u";
  }

  // NOLINTNEXTLINE(readability-identifier-naming): Google style accessor.
  [[nodiscard]] const Style& style() const { return style_; }

 private:
  const Style& style_;
};

/** Names an instance's elements and triples with indices from 1. */
class Notation : public Symbols {
 public:
  Notation(const Layout& layout, const Style& style)
      : Symbols(style), layout_(layout) {}

  [[nodiscard]] Styled Name(dm::W w) const {
    const reduce::Tip tip = layout_.Role(w);
    return style().Span(
        Tone::kAccent,
        std::format("{}{}[{}]", Tip(tip.negated), Index(tip.i), tip.j + 1)
    );
  }

  [[nodiscard]] Styled Name(dm::X x) const {
    return CoreName(layout_.Role(x), Tone::kSecondary, "a", true);
  }

  [[nodiscard]] Styled Name(dm::Y y) const {
    return CoreName(layout_.Role(y), Tone::kTertiary, "b", false);
  }

  [[nodiscard]] Styled Name(dm::Element element) const {
    return std::visit([&](auto part) { return Name(part); }, element);
  }

  [[nodiscard]] Styled Name(const dm::Triple& triple) const {
    const auto comma = style().Span(Tone::kPlain, ", ");
    return style().Span(Tone::kPlain, "(") + Name(triple.w) + comma +
           Name(triple.x) + comma + Name(triple.y) +
           style().Span(Tone::kPlain, ")");
  }

 private:
  [[nodiscard]] Styled CoreName(
      const CoreRole& role,
      Tone tone,
      std::string_view core,
      bool first
  ) const {
    const std::string text = std::visit(
        [&](const auto& part) -> std::string {
          using Part = std::decay_t<decltype(part)>;
          if constexpr (std::is_same_v<Part, Core>) {
            return std::format("{}{}[{}]", core, Index(part.i), part.j + 1);
          } else if constexpr (std::is_same_v<Part, ClausePart>) {
            return std::format("s{}[{}]", Set(first), part.j + 1);
          } else {
            return std::format("g{}[{}]", Set(first), part.k + 1);
          }
        },
        role
    );
    return style().Span(tone, text);
  }

  const Layout& layout_;
};

/** Tracks the triple limit across groups and omissions in one group. */
class Budget {
 public:
  explicit Budget(std::size_t limit) : left_(limit) {}

  /**
   * Returns how many of the requested triples fit in the remaining budget.
   * It saves the rest for the omission message.
   */
  std::size_t Take(std::size_t count) {
    const std::size_t shown = std::min(count, left_);
    left_ -= shown;
    hidden_ += count - shown;
    return shown;
  }

  /** Reports and resets the omission count. The budget stays in effect. */
  void WriteHidden(std::ostream& output, const Style& style) {
    if (hidden_ == 0) return;
    std::println(
        output,
        "  {}",
        style.Paint(
            Tone::kMuted,
            std::format(
                "{} {} more triple{}. Increase -limit to show more.",
                style.glyphs().ellipsis,
                style.Number(hidden_),
                hidden_ == 1 ? "" : "s"
            )
        )
    );
    hidden_ = 0;
  }

 private:
  std::size_t left_;
  std::size_t hidden_ = 0;
};

/**
 * Writes the label after `margin` spaces and separates items by `gap` spaces.
 * If a row already has an item and the next one would pass `kWidth`, the
 * writer starts a new row at the first item's column. A single wide item
 * can extend past `kWidth`.
 */
void WriteRow(
    std::ostream& output,
    const Styled& label,
    std::size_t label_width,
    std::span<const Styled> items,
    std::size_t gap = 2,
    std::size_t margin = 2
) {
  const std::size_t indent = margin + label_width + 2;
  std::string line =
      std::string(margin, ' ') + terminal::PadRight(label, label_width) + "  ";
  std::size_t column = indent;
  bool first = true;
  for (const Styled& item : items) {
    if (!first && column + gap + item.width > kWidth) {
      std::println(output, "{}", line);
      line = std::string(indent, ' ');
      column = indent;
      first = true;
    }
    if (!first) {
      line += std::string(gap, ' ');
      column += gap;
    }
    line += item.text;
    column += item.width;
    first = false;
  }
  std::println(output, "{}", line);
}

void WriteHeading(
    std::ostream& output,
    std::string_view title,
    std::uint64_t triples,
    const Style& style
) {
  std::println(
      output,
      "{} {}",
      style.Paint(Tone::kHeading, title),
      style.Paint(
          Tone::kMuted,
          std::format(
              "({} triple{})",
              style.Number(triples),
              triples == 1 ? "" : "s"
          )
      )
  );
}

std::size_t MaxWidth(std::uint32_t count, auto name) {
  std::size_t width = 0;
  for (std::uint32_t index = 0; index < count; ++index) {
    width = std::max(width, name(index).width);
  }
  return width;
}

void WriteTruth(
    std::ostream& output,
    const Reduction& reduction,
    const Notation& notation,
    Budget& budget,
    const Style& style
) {
  const Layout& l = reduction.layout();
  const auto& triples = reduction.instance();
  WriteHeading(
      output,
      "Truth setting",
      2 * std::uint64_t{l.n()} * l.m(),
      style
  );
  const std::size_t variable_width =
      MaxWidth(l.n(), [&](std::uint32_t i) { return notation.Variable(i); });
  for (std::uint32_t i = 0; i < l.n(); ++i) {
    for (const bool value : {true, false}) {
      const std::size_t shown = budget.Take(l.m());
      if (shown == 0) continue;
      std::vector<Styled> items;
      for (std::uint32_t j = 0; j < shown; ++j) {
        const dm::TripleId id{2 * (i * l.m() + j) + (value ? 0U : 1U)};
        items.push_back(notation.Name(triples[id]));
      }
      const Styled variable = value ? notation.Variable(i) : Styled{};
      const Styled label =
          style.Span(
              Tone::kPlain,
              terminal::PadRight(variable, variable_width) + "  "
          ) +
          notation.Gadget(i, value);
      WriteRow(output, label, label.width, items);
    }
  }
  budget.WriteHidden(output, style);
}

void WriteSatisfaction(
    std::ostream& output,
    const Reduction& reduction,
    const Notation& notation,
    Budget& budget,
    const Style& style
) {
  const Layout& l = reduction.layout();
  WriteHeading(output, "Satisfaction testing", 3 * std::uint64_t{l.m()}, style);
  const std::size_t width =
      MaxWidth(l.m(), [&](std::uint32_t j) { return notation.Clause(j); });
  const std::uint32_t start = l.q();
  for (std::uint32_t j = 0; j < l.m(); ++j) {
    const std::size_t shown = budget.Take(3);
    if (shown == 0) continue;
    std::vector<Styled> items;
    for (std::uint32_t position = 0; position < shown; ++position) {
      const dm::TripleId id{start + 3 * j + position};
      items.push_back(notation.Name(reduction.instance()[id]));
    }
    WriteRow(output, notation.Clause(j), width, items);
  }
  budget.WriteHidden(output, style);
}

void WriteGarbage(
    std::ostream& output,
    const Reduction& reduction,
    const Notation& notation,
    Listing listing,
    Budget& budget,
    const Style& style
) {
  const Layout& l = reduction.layout();
  const std::uint32_t pairs = l.GarbagePairs();
  WriteHeading(
      output,
      "Garbage collection",
      std::uint64_t{l.q()} * pairs,
      style
  );
  if (pairs == 0) return;
  if (listing == Listing::kGadgets) {
    std::println(
        output,
        "  {}",
        style.Paint(
            Tone::kMuted,
            std::format(
                "each of the {} tips forms a triple with each garbage pair "
                "(g{}[k], g{}[k]), k = 1{}{}",
                style.Number(l.q()),
                notation.Set(true),
                notation.Set(false),
                style.glyphs().ellipsis,
                style.Number(pairs)
            )
        )
    );
    return;
  }
  const std::uint32_t start = l.q() + 3 * l.m();
  const auto label = [&](std::uint32_t k) {
    return style.Span(Tone::kStrong, std::format("k = {}", k + 1));
  };
  const std::size_t width = MaxWidth(pairs, label);
  for (std::uint32_t k = 0; k < pairs; ++k) {
    const std::size_t shown = budget.Take(l.q());
    if (shown == 0) continue;
    std::vector<Styled> items;
    for (std::uint32_t w = 0; w < shown; ++w) {
      const dm::TripleId id{start + k * l.q() + w};
      items.push_back(notation.Name(reduction.instance()[id]));
    }
    WriteRow(output, label(k), width, items);
  }
  budget.WriteHidden(output, style);
}

}  // namespace

void WriteFormula(
    std::ostream& output,
    const sat::Formula& formula,
    const Style& style
) {
  const Symbols symbols(style);
  const auto clauses = static_cast<std::uint32_t>(formula.clauses().size());
  const auto count = [&](std::uint64_t value, std::string_view noun) {
    return std::format(
        "{} {}{}",
        style.Number(value),
        noun,
        value == 1 ? "" : "s"
    );
  };
  std::println(
      output,
      "{}: {}",
      style.Paint(Tone::kHeading, "3SAT"),
      style.Paint(
          Tone::kMuted,
          count(formula.variables(), "variable") + ", " +
              count(formula.clauses().size(), "clause")
      )
  );
  const std::size_t width =
      MaxWidth(clauses, [&](std::uint32_t j) { return symbols.Clause(j); });
  for (std::uint32_t j = 0; j < clauses; ++j) {
    const auto& clause = formula.clauses()[j];
    std::println(
        output,
        "  {}  {}{}{}{}{}",
        terminal::PadRight(symbols.Clause(j), width),
        symbols.Literal(clause[0]),
        symbols.Or(),
        symbols.Literal(clause[1]),
        symbols.Or(),
        symbols.Literal(clause[2])
    );
  }
}

void WriteSize(std::ostream& output, const Size& size, const Style& style) {
  const bool unicode = style.unicode();
  std::println(
      output,
      "{}: q = 2mn = {}, |M| = 2mn + 3m + {} = {} + {} + {} = {}",
      style.Paint(Tone::kHeading, "3DM"),
      style.Number(size.q),
      unicode ? "2m²n(n−1)" : "2m^2n(n-1)",
      style.Number(size.truth),
      style.Number(size.satisfaction),
      style.Number(size.garbage),
      style.Paint(Tone::kStrong, style.Number(size.Triples()))
  );
}

void WriteTriples(
    std::ostream& output,
    const Reduction& reduction,
    Listing listing,
    std::size_t limit,
    const Style& style
) {
  if (listing == Listing::kNone) return;
  const Notation notation(reduction.layout(), style);
  Budget budget(limit);
  WriteTruth(output, reduction, notation, budget, style);
  std::println(output);
  WriteSatisfaction(output, reduction, notation, budget, style);
  std::println(output);
  WriteGarbage(output, reduction, notation, listing, budget, style);
}

void WriteMatching(
    std::ostream& output,
    const Reduction& reduction,
    const dm::VerifiedMatching& matching,
    std::size_t limit,
    const Style& style
) {
  const Layout& l = reduction.layout();
  const Notation notation(l, style);
  std::println(
      output,
      "{}: {}",
      style.Paint(Tone::kHeading, "Matching"),
      style.Paint(
          Tone::kMuted,
          std::format(
              "{} triples cover each of the {} elements exactly once",
              style.Number(matching.ids().size()),
              style.Number(3 * std::uint64_t{l.q()})
          )
      )
  );
  std::vector<bool> values(l.n(), false);
  std::vector<std::pair<std::uint32_t, dm::W>> clause_tips;
  std::vector<std::pair<std::uint32_t, dm::W>> garbage_tips;
  for (const dm::TripleId id : matching.ids()) {
    const TripleRole role = reduction.Role(id);
    if (const auto* truth = std::get_if<TruthTriple>(&role)) {
      if (truth->j == 0) values[truth->i] = truth->value;
    } else if (const auto* clause = std::get_if<ClauseTriple>(&role)) {
      clause_tips.emplace_back(clause->j, reduction.instance()[id].w);
    } else {
      const auto& garbage = std::get<GarbageTriple>(role);
      garbage_tips.emplace_back(garbage.k, garbage.tip);
    }
  }
  std::ranges::sort(clause_tips);
  std::ranges::sort(garbage_tips);
  Budget budget(limit);
  const std::size_t variable_width =
      MaxWidth(l.n(), [&](std::uint32_t i) { return notation.Variable(i); });
  for (std::uint32_t i = 0; i < l.n(); ++i) {
    const std::size_t shown = budget.Take(l.m());
    if (shown == 0) continue;
    std::vector<Styled> items{style.Span(Tone::kMuted, "leaves free")};
    for (std::uint32_t j = 0; j < shown; ++j) {
      items.push_back(notation.Name(values[i] ? l.u[i, j] : l.not_u[i, j]));
    }
    const Styled label =
        style.Span(
            Tone::kPlain,
            terminal::PadRight(notation.Variable(i), variable_width) +
                std::format(" = {}  ", values[i] ? 1 : 0)
        ) +
        notation.Gadget(i, values[i]);
    WriteRow(output, label, label.width, items, 1);
  }
  const std::size_t clause_width =
      MaxWidth(l.m(), [&](std::uint32_t j) { return notation.Clause(j); });
  for (const auto& [j, tip] : clause_tips) {
    if (budget.Take(1) == 0) continue;
    const std::vector<Styled> items{
        style.Span(Tone::kMuted, "covers"),
        notation.Name(tip)
    };
    WriteRow(output, notation.Clause(j), clause_width, items, 1);
  }
  if (!garbage_tips.empty()) {
    const std::size_t shown = budget.Take(garbage_tips.size());
    if (shown > 0) {
      std::vector<Styled> items{style.Span(Tone::kMuted, "cover")};
      for (std::size_t index = 0; index < shown; ++index) {
        items.push_back(notation.Name(garbage_tips[index].second));
      }
      const Styled label = style.Span(
          Tone::kStrong,
          std::format("g{}, g{}", notation.Set(true), notation.Set(false))
      );
      WriteRow(output, label, label.width, items, 1);
    }
  }
  budget.WriteHidden(output, style);
}

void WriteModel(
    std::ostream& output,
    const sat::Model& model,
    const Style& style
) {
  const sat::Assignment& values = model.assignment();
  const Symbols symbols(style);
  std::vector<Styled> items;
  for (std::uint32_t i = 0; i < values.Size(); ++i) {
    items.push_back(
        symbols.Variable(i) +
        style.Span(
            Tone::kPlain,
            std::format(" = {}", values[sat::Variable{i}] ? 1 : 0)
        )
    );
  }
  const Styled label = style.Span(Tone::kGood, "satisfiable");
  WriteRow(output, label, label.width, items, 2, 0);
}

std::string FormatViolation(
    const Reduction& reduction,
    const dm::Violation& violation,
    const Style& style
) {
  const Notation notation(reduction.layout(), style);
  return std::visit(
      [&](const auto& problem) -> std::string {
        using Problem = std::decay_t<decltype(problem)>;
        if constexpr (std::is_same_v<Problem, dm::UnknownTriple>) {
          return std::format(
              "triple {} does not exist",
              std::to_underlying(problem.id)
          );
        } else if constexpr (std::is_same_v<Problem, dm::Uncovered>) {
          return std::format(
              "no triple in the matching covers {}",
              notation.Name(problem.element).text
          );
        } else {
          return std::format(
              "{} is in both triples {} and {}",
              notation.Name(problem.element).text,
              std::to_underlying(problem.first),
              std::to_underlying(problem.second)
          );
        }
      },
      violation
  );
}

}  // namespace reduce
