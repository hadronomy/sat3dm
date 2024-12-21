#include <cstddef>
#include <cstdint>
#include <format>
#include <random>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include <catch2/catch_message.hpp>
#include <catch2/catch_test_macros.hpp>

#include "dm/instance.h"
#include "dm/solve.h"
#include "reduce/layout.h"
#include "reduce/reduction.h"
#include "sat/formula.h"

namespace {

using reduce::Layout;
using sat::Clause;
using sat::Formula;
using sat::Literal;
using sat::Variable;

constexpr std::uint64_t kMaxTriples = 1'000'000;

/** Formats a formula as DIMACS CNF for test failure messages. */
std::string Dimacs(const Formula& formula) {
  std::string text =
      std::format("p cnf {} {}", formula.variables(), formula.clauses().size());
  for (const Clause& clause : formula.clauses()) {
    text += " |";
    for (const Literal literal : clause) {
      const auto number = std::to_underlying(literal.variable()) + 1;
      text += std::format(" {}{}", literal.negated() ? "-" : "", number);
    }
  }
  return text;
}

/** Finds all models by trying all 2ⁿ assignments. */
std::vector<sat::Model> Models(const Formula& formula) {
  std::vector<sat::Model> models;
  for (std::uint64_t bits = 0; bits < (std::uint64_t{1} << formula.variables());
       ++bits) {
    sat::Assignment values(formula.variables());
    for (std::uint32_t i = 0; i < formula.variables(); ++i) {
      values.Set(Variable{i}, (bits >> i & 1U) != 0);
    }
    if (auto model = sat::Check(formula, std::move(values))) {
      models.push_back(std::move(*model));
    }
  }
  return models;
}

/** Generates all clauses with three distinct literals over the given variables.
 */
std::vector<Clause> AllClauses(std::uint32_t variables) {
  std::vector<Literal> literals;
  for (std::uint32_t i = 0; i < variables; ++i) {
    literals.emplace_back(Variable{i}, false);
    literals.emplace_back(Variable{i}, true);
  }
  std::vector<Clause> clauses;
  for (std::size_t a = 0; a < literals.size(); ++a) {
    for (std::size_t b = a + 1; b < literals.size(); ++b) {
      for (std::size_t c = b + 1; c < literals.size(); ++c) {
        clauses.push_back({literals[a], literals[b], literals[c]});
      }
    }
  }
  return clauses;
}

/** Checks both directions of Theorem 3.2 for one formula. */
void CheckTheorem(const Formula& formula) {
  CAPTURE(Dimacs(formula));
  const auto reduction = reduce::Reduce(formula, kMaxTriples);
  REQUIRE(reduction.has_value());
  const auto models = Models(formula);
  for (const sat::Model& model : models) {
    CHECK(dm::Check(reduction->instance(), reduction->Forward(model)));
  }
  const auto result = dm::Solve(reduction->instance(), kMaxTriples);
  REQUIRE_FALSE(std::holds_alternative<dm::LimitReached>(result));
  const auto* found = std::get_if<dm::Found>(&result);
  CHECK((found != nullptr) == !models.empty());
  if (found == nullptr) return;
  const auto matching = dm::Check(reduction->instance(), found->matching);
  REQUIRE(matching.has_value());
  CHECK(sat::Check(formula, reduction->Backward(*matching)).has_value());
}

Formula Make(std::uint32_t variables, std::vector<Clause> clauses) {
  auto formula = Formula::Make(variables, std::move(clauses));
  REQUIRE(formula.has_value());
  return std::move(*formula);
}

TEST_CASE("The layout gives each element one name", "[reduce]") {
  const Layout l(3, 4);
  CHECK(l.q() == 24);
  CHECK(l.GarbagePairs() == 8);
  std::set<std::uint32_t> w;
  std::set<std::uint32_t> x;
  for (std::uint32_t i = 0; i < 3; ++i) {
    for (std::uint32_t j = 0; j < 4; ++j) {
      for (const dm::W tip : {l.u[i, j], l.not_u[i, j]}) {
        w.insert(std::to_underlying(tip));
        const reduce::Tip role = l.Role(tip);
        CHECK(role.i == i);
        CHECK(role.j == j);
        CHECK(role.negated == (tip == l.not_u[i, j]));
      }
      x.insert(std::to_underlying(l.a[i, j]));
      CHECK(std::to_underlying(l.a[i, j]) == std::to_underlying(l.b[i, j]));
      const reduce::CoreRole role = l.Role(l.a[i, j]);
      const auto* core = std::get_if<reduce::Core>(&role);
      REQUIRE(core != nullptr);
      CHECK(core->i == i);
      CHECK(core->j == j);
    }
  }
  for (std::uint32_t j = 0; j < 4; ++j) {
    x.insert(std::to_underlying(l.s1[j]));
    CHECK(std::holds_alternative<reduce::ClausePart>(l.Role(l.s2[j])));
  }
  for (std::uint32_t k = 0; k < 8; ++k) {
    x.insert(std::to_underlying(l.g1[k]));
    CHECK(std::holds_alternative<reduce::GarbagePart>(l.Role(l.g2[k])));
  }
  CHECK(w.size() == 24);
  CHECK(x.size() == 24);
  CHECK(*w.rbegin() == 23);
  CHECK(*x.rbegin() == 23);
}

TEST_CASE("The instance has the sizes given by the reduction", "[reduce]") {
  const Formula formula = Make(
      3,
      {{Literal(Variable{0}, false),
        Literal(Variable{1}, true),
        Literal(Variable{2}, false)},
       {Literal(Variable{0}, true),
        Literal(Variable{1}, false),
        Literal(Variable{2}, false)}}
  );
  const reduce::Size size = reduce::Measure(formula);
  CHECK(size.q == 12);
  CHECK(size.truth == 12);
  CHECK(size.satisfaction == 6);
  CHECK(size.garbage == 48);
  CHECK(size.Triples() == 66);
  const auto reduction = reduce::Reduce(formula, kMaxTriples);
  REQUIRE(reduction.has_value());
  CHECK(reduction->instance().q() == 12);
  CHECK(reduction->instance().triples().size() == 66);
}

TEST_CASE("The role of each triple gives its elements", "[reduce]") {
  const Formula formula = Make(
      3,
      {{Literal(Variable{0}, false),
        Literal(Variable{1}, true),
        Literal(Variable{2}, false)},
       {Literal(Variable{0}, true),
        Literal(Variable{1}, false),
        Literal(Variable{2}, false)}}
  );
  const auto reduction = reduce::Reduce(formula, kMaxTriples);
  REQUIRE(reduction.has_value());
  const Layout& l = reduction->layout();
  const auto triples = reduction->instance().triples();
  for (std::uint32_t index = 0; index < triples.size(); ++index) {
    CAPTURE(index);
    const dm::Triple& triple = triples[index];
    const auto role = reduction->Role(dm::TripleId{index});
    if (const auto* truth = std::get_if<reduce::TruthTriple>(&role)) {
      const auto [i, j, value] = *truth;
      const dm::Triple expected =
          value ? dm::Triple{l.not_u[i, j], l.a[i, j], l.b[i, j]}
                : dm::Triple{l.u[i, j], l.a[i, l.Next(j)], l.b[i, j]};
      CHECK(triple == expected);
    } else if (const auto* clause = std::get_if<reduce::ClauseTriple>(&role)) {
      const Literal literal = formula.clauses()[clause->j][clause->position];
      CHECK(
          triple == dm::Triple{
                        l.TipOf(literal, clause->j),
                        l.s1[clause->j],
                        l.s2[clause->j]
                    }
      );
    } else {
      const auto& garbage = std::get<reduce::GarbageTriple>(role);
      CHECK(
          triple == dm::Triple{garbage.tip, l.g1[garbage.k], l.g2[garbage.k]}
      );
    }
  }
}

TEST_CASE(
    "Reduce rejects an instance that exceeds the triple limit",
    "[reduce]"
) {
  const Formula formula = Make(
      3,
      {{Literal(Variable{0}, false),
        Literal(Variable{1}, true),
        Literal(Variable{2}, false)}}
  );
  const auto reduction = reduce::Reduce(formula, 10);
  REQUIRE_FALSE(reduction.has_value());
  CHECK(reduction.error().limit == 10);
  CHECK(reduction.error().size.Triples() == 6 + 3 + 12);
}

TEST_CASE("A formula with no clauses gives an empty instance", "[reduce]") {
  CheckTheorem(Make(0, {}));
  CheckTheorem(Make(4, {}));
}

TEST_CASE(
    "The reduction preserves satisfiability in an exhaustive set of small "
    "formulas",
    "[reduce][theorem]"
) {
  for (std::uint32_t variables = 2; variables <= 3; ++variables) {
    const auto clauses = AllClauses(variables);
    for (const Clause& first : clauses) {
      CheckTheorem(Make(variables, {first}));
      for (const Clause& second : clauses) {
        CheckTheorem(Make(variables, {first, second}));
        if (variables == 2) {
          for (const Clause& third : clauses) {
            CheckTheorem(Make(variables, {first, second, third}));
          }
        }
      }
    }
  }
}

TEST_CASE(
    "The formula with all eight sign patterns gives no matching",
    "[reduce][theorem]"
) {
  const auto clauses = AllClauses(3);
  std::vector<Clause> all;
  for (const Clause& clause : clauses) {
    if (clause[0].variable() != clause[1].variable() &&
        clause[1].variable() != clause[2].variable()) {
      all.push_back(clause);
    }
  }
  REQUIRE(all.size() == 8);
  const Formula formula = Make(3, all);
  CHECK(Models(formula).empty());
  CheckTheorem(formula);
}

TEST_CASE(
    "The reduction preserves satisfiability in random formulas",
    "[reduce][theorem]"
) {
  std::mt19937 random(3227);
  for (int round = 0; round < 300; ++round) {
    const std::uint32_t variables = 3 + random() % 4;
    const std::size_t count = 1 + random() % 7;
    const auto choices = AllClauses(variables);
    std::vector<Clause> clauses;
    for (std::size_t index = 0; index < count; ++index) {
      clauses.push_back(choices[random() % choices.size()]);
    }
    CheckTheorem(Make(variables, std::move(clauses)));
  }
}

}  // namespace
