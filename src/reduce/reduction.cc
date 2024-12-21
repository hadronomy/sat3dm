#include "reduce/reduction.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <limits>
#include <utility>
#include <variant>
#include <vector>

#include "dm/instance.h"
#include "reduce/layout.h"
#include "sat/formula.h"

namespace reduce {

namespace {

constexpr std::uint64_t kSaturated = std::numeric_limits<std::uint64_t>::max();

std::uint64_t Multiply(std::uint64_t left, std::uint64_t right) {
  if (left != 0 && right > kSaturated / left) return kSaturated;
  return left * right;
}

std::uint64_t Add(std::uint64_t left, std::uint64_t right) {
  return right > kSaturated - left ? kSaturated : left + right;
}

dm::TripleId Id(std::uint64_t index) {
  return dm::TripleId{static_cast<std::uint32_t>(index)};
}

}  // namespace

std::uint64_t Size::Triples() const {
  return Add(Add(truth, satisfaction), garbage);
}

Size Measure(const sat::Formula& formula) {
  const std::uint64_t n = formula.variables();
  const std::uint64_t m = formula.clauses().size();
  const std::uint64_t q = Multiply(2 * n, m);
  return {
      .q = q,
      .truth = q,
      .satisfaction = Multiply(3, m),
      .garbage = Multiply(q, n == 0 ? 0 : Multiply(m, n - 1)),
  };
}

TripleRole Reduction::Role(dm::TripleId id) const {
  const Layout& l = layout_;
  const std::uint32_t index = std::to_underlying(id);
  const std::uint32_t clauses_start = l.q();
  const std::uint32_t garbage_start = clauses_start + 3 * l.m();
  if (index < clauses_start) {
    const std::uint32_t cell = index / 2;
    return TruthTriple{
        .i = cell / l.m(),
        .j = cell % l.m(),
        .value = index % 2 == 0,
    };
  }
  if (index < garbage_start) {
    const std::uint32_t offset = index - clauses_start;
    return ClauseTriple{.j = offset / 3, .position = offset % 3};
  }
  const std::uint32_t offset = index - garbage_start;
  return GarbageTriple{.k = offset / l.q(), .tip = dm::W{offset % l.q()}};
}

bool Reduction::IsFree(dm::W tip, const sat::Assignment& values) const {
  const Tip role = layout_.Role(tip);
  return role.negated != values[sat::Variable{role.i}];
}

dm::Matching Reduction::Forward(const sat::Model& model) const {
  const Layout& l = layout_;
  const sat::Assignment& values = model.assignment();
  dm::Matching matching;
  matching.reserve(l.q());
  for (std::uint32_t cell = 0; cell < l.n() * l.m(); ++cell) {
    const bool value = values[sat::Variable{cell / l.m()}];
    matching.push_back(Id(2 * cell + (value ? 0 : 1)));
  }
  std::vector<bool> taken(l.q(), false);
  const std::uint32_t clauses_start = l.q();
  for (std::uint32_t j = 0; j < l.m(); ++j) {
    const sat::Clause& clause = formula_.clauses()[j];
    const auto position =
        std::ranges::find_if(clause, [&](sat::Literal literal) {
          return values.Satisfies(literal);
        });
    const auto p = static_cast<std::uint32_t>(position - clause.begin());
    matching.push_back(Id(clauses_start + 3 * std::uint64_t{j} + p));
    taken[std::to_underlying(l.TipOf(*position, j))] = true;
  }
  const std::uint64_t garbage_start = clauses_start + 3 * l.m();
  std::uint64_t k = 0;
  for (std::uint32_t w = 0; w < l.q(); ++w) {
    if (!IsFree(dm::W{w}, values) || taken[w]) continue;
    matching.push_back(Id(garbage_start + k * l.q() + w));
    ++k;
  }
  return matching;
}

sat::Assignment Reduction::Backward(
    const dm::VerifiedMatching& matching
) const {
  const Layout& l = layout_;
  sat::Assignment values(l.n());
  for (const dm::TripleId id : matching.ids()) {
    const TripleRole role = Role(id);
    const auto* truth = std::get_if<TruthTriple>(&role);
    if (truth != nullptr && truth->j == 0) {
      values.Set(sat::Variable{truth->i}, truth->value);
    }
  }
  return values;
}

std::expected<Reduction, TooLarge> Reduce(
    const sat::Formula& formula,
    std::uint64_t max_triples
) {
  const Size size = Measure(formula);
  const std::uint64_t limit = std::min<std::uint64_t>(
      max_triples,
      std::numeric_limits<std::uint32_t>::max()
  );
  if (size.Triples() > limit) {
    return std::unexpected(TooLarge{.size = size, .limit = max_triples});
  }
  const Layout l(
      formula.variables(),
      static_cast<std::uint32_t>(formula.clauses().size())
  );
  std::vector<dm::Triple> triples;
  triples.reserve(size.Triples());
  for (std::uint32_t i = 0; i < l.n(); ++i) {
    for (std::uint32_t j = 0; j < l.m(); ++j) {
      triples.push_back({.w = l.not_u[i, j], .x = l.a[i, j], .y = l.b[i, j]});
      triples.push_back(
          {.w = l.u[i, j], .x = l.a[i, l.Next(j)], .y = l.b[i, j]}
      );
    }
  }
  for (std::uint32_t j = 0; j < l.m(); ++j) {
    for (const sat::Literal literal : formula.clauses()[j]) {
      triples.push_back({.w = l.TipOf(literal, j), .x = l.s1[j], .y = l.s2[j]});
    }
  }
  for (std::uint32_t k = 0; k < l.GarbagePairs(); ++k) {
    for (std::uint32_t w = 0; w < l.q(); ++w) {
      triples.push_back({.w = dm::W{w}, .x = l.g1[k], .y = l.g2[k]});
    }
  }
  return Reduction(formula, dm::Instance(l.q(), std::move(triples)));
}

}  // namespace reduce
