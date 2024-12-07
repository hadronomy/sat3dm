#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include <catch2/catch_message.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include "diagnostics/diagnostic.h"
#include "diagnostics/source.h"
#include "sat/dimacs.h"
#include "sat/formula.h"

namespace {

using sat::Clause;
using sat::Formula;
using sat::FormulaError;
using sat::Literal;
using sat::Variable;

Literal Positive(std::uint32_t variable) {
  return Literal(Variable{variable}, false);
}

Literal Negative(std::uint32_t variable) {
  return Literal(Variable{variable}, true);
}

std::vector<std::string> Codes(const diag::DiagnosticSet& diagnostics) {
  std::vector<std::string> codes;
  for (const auto& diagnostic : diagnostics.items) {
    codes.push_back(diagnostic.code);
  }
  return codes;
}

TEST_CASE(
    "Negating a literal changes its sign and preserves its variable",
    "[sat]"
) {
  const Literal literal = Negative(7);
  CHECK(literal.variable() == Variable{7});
  CHECK(literal.negated());
  CHECK(~literal == Positive(7));
  CHECK(~~literal == literal);
  CHECK(literal != Positive(7));
}

TEST_CASE(
    "Formula::Make accepts a variable and its negation in one clause",
    "[sat]"
) {
  const auto formula =
      Formula::Make(2, {Clause{Positive(0), Negative(0), Positive(1)}});
  REQUIRE(formula.has_value());
  CHECK(formula->variables() == 2);
  CHECK(formula->clauses().size() == 1);
}

TEST_CASE(
    "Formula::Make reports unknown variables and repeated literals",
    "[sat]"
) {
  const auto formula = Formula::Make(
      2,
      {Clause{Positive(0), Positive(2), Positive(1)},
       Clause{Negative(1), Positive(0), Negative(1)}}
  );
  REQUIRE_FALSE(formula.has_value());
  const auto& errors = formula.error();
  REQUIRE(errors.size() == 2);
  CHECK(errors[0].kind == FormulaError::Kind::kUnknownVariable);
  CHECK(errors[0].clause == 0);
  CHECK(errors[0].position == 1);
  CHECK(errors[1].kind == FormulaError::Kind::kRepeatedLiteral);
  CHECK(errors[1].clause == 1);
  CHECK(errors[1].position == 2);
}

TEST_CASE(
    "Check returns a model or the index of the first false clause",
    "[sat]"
) {
  const auto formula = Formula::Make(
      3,
      {Clause{Positive(0), Negative(1), Positive(2)},
       Clause{Negative(0), Positive(1), Positive(2)}}
  );
  REQUIRE(formula.has_value());
  sat::Assignment values(3);
  values.Set(Variable{0}, true);
  const auto refuted = sat::Check(*formula, values);
  REQUIRE_FALSE(refuted.has_value());
  CHECK(refuted.error().clause == 1);
  values.Set(Variable{1}, true);
  const auto model = sat::Check(*formula, values);
  REQUIRE(model.has_value());
  CHECK(model->assignment()[Variable{0}]);
  CHECK(model->assignment()[Variable{1}]);
  CHECK_FALSE(model->assignment()[Variable{2}]);
}

TEST_CASE(
    "The parser reads clauses that span lines and stops at the percent marker",
    "[sat][dimacs]"
) {
  const auto source = diag::SourceFile::From(
      "phi.cnf",
      "c two clauses\n"
      "p cnf 4 2\n"
      "1 -2\n"
      "  3 0 -1 2 4 0\n"
      "%\n"
      "0\n"
  );
  const auto formula = sat::ParseDimacs(source);
  REQUIRE(formula.has_value());
  CHECK(formula->variables() == 4);
  REQUIRE(formula->clauses().size() == 2);
  CHECK(formula->clauses()[0] == Clause{Positive(0), Negative(1), Positive(2)});
  CHECK(formula->clauses()[1] == Clause{Negative(0), Positive(1), Positive(3)});
}

TEST_CASE("The parser accepts a DIMACS file with no clauses", "[sat][dimacs]") {
  const auto formula =
      sat::ParseDimacs(diag::SourceFile::From("empty.cnf", "p cnf 0 0\n"));
  REQUIRE(formula.has_value());
  CHECK(formula->variables() == 0);
  CHECK(formula->clauses().empty());
}

struct BadFile {
  std::string_view text;
  std::vector<std::string> codes;
};

TEST_CASE(
    "The parser reports the expected codes for invalid DIMACS files",
    "[sat][dimacs]"
) {
  const auto file = GENERATE(
      BadFile{"", {"E0001"}},
      BadFile{"1 2 3 0\n", {"E0001"}},
      BadFile{"p cnf 3\n1 2 3 0\n", {"E0002"}},
      BadFile{"p dnf 3 1\n1 2 3 0\n", {"E0002"}},
      BadFile{"p cnf 3 1\np cnf 3 1\n1 2 3 0\n", {"E0003"}},
      BadFile{"p cnf 3 1\n1 x 3 0\n", {"E0004"}},
      BadFile{"p cnf 3 1\n1 2 0\n", {"E0005"}},
      BadFile{"p cnf 4 1\n1 2 3 4 0\n", {"E0005"}},
      BadFile{"p cnf 3 1\n1 2 3\n", {"E0006", "E0007"}},
      BadFile{"p cnf 3 2\n1 2 3 0\n", {"E0007"}},
      BadFile{"p cnf 3 1\n1 2 4 0\n", {"E0008"}},
      BadFile{"p cnf 3 1\n1 -2 1 0\n", {"E0009"}}
  );
  CAPTURE(file.text);
  const auto formula = sat::ParseDimacs(
      diag::SourceFile::From("bad.cnf", std::string(file.text))
  );
  REQUIRE_FALSE(formula.has_value());
  CHECK(Codes(formula.error()) == file.codes);
}

}  // namespace
