#include "sat/dimacs.h"

#include <charconv>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <format>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include "diagnostics/diagnostic.h"
#include "diagnostics/source.h"
#include "sat/formula.h"

namespace sat {

namespace {

/**
 * Caps both the declared variable count and the magnitude of a DIMACS
 * literal. DIMACS starts numbering at 1, so the highest accepted number
 * becomes an index one below this cap and fits in the 31 index bits of
 * Literal.
 */
constexpr std::uint64_t kMaxVariables = (std::uint64_t{1} << 31U) - 1;

struct Word {
  std::string_view text;
  diag::SourceSpan span;
};

struct Problem {
  std::uint32_t variables;
  std::uint64_t clauses;
  diag::SourceSpan clauses_span;
};

/** Keeps one source span per word, including words that fail to parse. */
struct WrittenClause {
  std::vector<Literal> literals;
  std::vector<diag::SourceSpan> spans;
  diag::SourceSpan span;
};

std::vector<Word> SplitWords(
    const diag::SourceFile& source,
    std::string_view line
) {
  std::vector<Word> words;
  std::size_t start = 0;
  while (start < line.size()) {
    start = line.find_first_not_of(" \t\r\f\v", start);
    if (start == std::string_view::npos) break;
    std::size_t end = line.find_first_of(" \t\r\f\v", start);
    if (end == std::string_view::npos) end = line.size();
    const auto text = line.substr(start, end - start);
    words.push_back({.text = text, .span = source.SpanOf(text)});
    start = end;
  }
  return words;
}

template <typename T>
std::optional<T> ParseNumber(std::string_view text) {
  T value{};
  const auto [end, error] =
      std::from_chars(text.data(), text.data() + text.size(), value);
  if (error != std::errc() || end != text.data() + text.size()) {
    return std::nullopt;
  }
  return value;
}

diag::SourceSpan Join(diag::SourceSpan first, diag::SourceSpan last) {
  return {.lo = first.lo, .hi = last.hi};
}

std::string Plural(std::uint64_t count, std::string_view noun) {
  return std::format("{} {}{}", count, noun, count == 1 ? "" : "s");
}

class Parser {
 public:
  explicit Parser(const diag::SourceFile& source) : source_(source) {}

  std::expected<Formula, diag::DiagnosticSet> Run() && {
    for (std::size_t number = 1; number <= source_.LineCount(); ++number) {
      const auto words = SplitWords(source_, source_.Line(number));
      if (words.empty() || words.front().text.starts_with('c')) continue;
      if (words.front().text == "%") break;
      if (words.front().text == "p") {
        ReadProblem(words);
      } else {
        for (const Word& word : words) ReadLiteral(word);
      }
    }
    FinishFile();
    auto formula = Validate();
    if (!diagnostics_.items.empty())
      return std::unexpected(std::move(diagnostics_));
    return std::move(*formula);
  }

 private:
  void ReadProblem(const std::vector<Word>& words) {
    if (problem_seen_) {
      diag::Error("E0003", "repeated problem line")
          .Label(
              Join(words.front().span, words.back().span),
              "this file already has a problem line"
          )
          .Emit(diagnostics_);
      return;
    }
    problem_seen_ = true;
    const auto span = Join(words.front().span, words.back().span);
    std::optional<std::uint64_t> variables;
    std::optional<std::uint64_t> clauses;
    if (words.size() == 4 && words[1].text == "cnf") {
      variables = ParseNumber<std::uint64_t>(words[2].text);
      clauses = ParseNumber<std::uint64_t>(words[3].text);
    }
    if (!variables || !clauses) {
      diag::Error("E0002", "invalid problem line")
          .Label(
              span,
              "write 'p cnf', the number of variables, and the number of "
              "clauses"
          )
          .Emit(diagnostics_);
      return;
    }
    if (*variables > kMaxVariables) {
      diag::Error("E0002", "invalid problem line")
          .Label(
              words[2].span,
              std::format(
                  "the variable count must be at most {}",
                  kMaxVariables
              )
          )
          .Emit(diagnostics_);
      return;
    }
    problem_ = Problem{
        .variables = static_cast<std::uint32_t>(*variables),
        .clauses = *clauses,
        .clauses_span = words[3].span,
    };
  }

  void ReadLiteral(const Word& word) {
    if (!problem_seen_ && !reported_missing_problem_) {
      reported_missing_problem_ = true;
      diag::Error("E0001", "missing problem line")
          .Label(word.span, "put the problem line before this clause")
          .Emit(diagnostics_);
    }
    const auto value = ParseNumber<std::int64_t>(word.text);
    if (!value || *value > static_cast<std::int64_t>(kMaxVariables) ||
        *value < -static_cast<std::int64_t>(kMaxVariables)) {
      diag::Error("E0004", "invalid literal")
          .Label(
              word.span,
              "use a literal such as 3 or -3. End the clause with 0"
          )
          .Emit(diagnostics_);
      clause_.spans.push_back(word.span);
      return;
    }
    if (*value == 0) {
      EndClause(word.span);
      return;
    }
    const auto variable =
        static_cast<std::uint32_t>((*value < 0 ? -*value : *value) - 1);
    clause_.literals.emplace_back(Variable{variable}, *value < 0);
    clause_.spans.push_back(word.span);
  }

  void EndClause(diag::SourceSpan zero) {
    clause_.span =
        clause_.spans.empty() ? zero : Join(clause_.spans.front(), zero);
    if (clause_.spans.size() != 3) {
      diag::Error("E0005", "clause must contain exactly three literals")
          .Label(
              clause_.span,
              clause_.spans.empty()
                  ? std::string("this clause has no literals")
                  : std::format(
                        "this clause has {}",
                        Plural(clause_.spans.size(), "literal")
                    )
          )
          .Emit(diagnostics_);
    }
    clauses_.push_back(std::move(clause_));
    clause_ = {};
  }

  void FinishFile() {
    if (!clause_.spans.empty()) {
      diag::Error("E0006", "clause lacks a final 0")
          .Label(
              Join(clause_.spans.front(), clause_.spans.back()),
              "end the clause with 0"
          )
          .Emit(diagnostics_);
    }
    if (!problem_seen_ && !reported_missing_problem_) {
      diag::Error("E0001", "missing problem line")
          .Label(
              {.lo = 0, .hi = source_.Line(1).size()},
              "add a problem line of the form 'p cnf <variables> <clauses>'"
          )
          .Emit(diagnostics_);
    }
    if (problem_ && problem_->clauses != clauses_.size()) {
      diag::Error("E0007", "wrong number of clauses")
          .Label(
              problem_->clauses_span,
              std::format(
                  "the problem line gives {}. The parser found {}",
                  Plural(problem_->clauses, "clause"),
                  clauses_.size()
              )
          )
          .Emit(diagnostics_);
    }
  }

  /**
   * Checks variable bounds and repeats if the problem line is valid. Only
   * clauses that end in `0` and have three accepted literal words reach
   * Formula::Make(). The saved indices map its errors to the original spans.
   */
  std::optional<Formula> Validate() {
    if (!problem_) return std::nullopt;
    std::vector<std::size_t> written;
    std::vector<Clause> clauses;
    for (std::size_t index = 0; index < clauses_.size(); ++index) {
      const WrittenClause& clause = clauses_[index];
      if (clause.literals.size() != 3 || clause.spans.size() != 3) continue;
      written.push_back(index);
      clauses.push_back(
          {clause.literals[0], clause.literals[1], clause.literals[2]}
      );
    }
    auto formula = Formula::Make(problem_->variables, std::move(clauses));
    if (formula) return std::move(*formula);
    for (const FormulaError& error : formula.error()) {
      const auto span = clauses_[written[error.clause]].spans[error.position];
      switch (error.kind) {
        case FormulaError::Kind::kUnknownVariable:
          diag::Error("E0008", "unknown variable")
              .Label(
                  span,
                  std::format(
                      "the problem line declares only {}",
                      Plural(problem_->variables, "variable")
                  )
              )
              .Emit(diagnostics_);
          break;
        case FormulaError::Kind::kRepeatedLiteral:
          diag::Error("E0009", "repeated literal")
              .Label(span, "this literal occurs earlier in the same clause")
              .Emit(diagnostics_);
          break;
      }
    }
    return std::nullopt;
  }

  const diag::SourceFile& source_;
  diag::DiagnosticSet diagnostics_;
  std::optional<Problem> problem_;
  bool problem_seen_ = false;
  bool reported_missing_problem_ = false;
  WrittenClause clause_;
  std::vector<WrittenClause> clauses_;
};

}  // namespace

std::expected<Formula, diag::DiagnosticSet> ParseDimacs(
    const diag::SourceFile& source
) {
  return Parser(source).Run();
}

}  // namespace sat
