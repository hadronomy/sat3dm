#include "sat/formula.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <utility>
#include <vector>

namespace sat {

std::expected<Formula, std::vector<FormulaError>> Formula::Make(
    std::uint32_t variables,
    std::vector<Clause> clauses
) {
  std::vector<FormulaError> errors;
  for (std::size_t clause = 0; clause < clauses.size(); ++clause) {
    const Clause& literals = clauses[clause];
    for (std::size_t position = 0; position < literals.size(); ++position) {
      const Literal literal = literals[position];
      if (std::to_underlying(literal.variable()) >= variables) {
        errors.push_back(
            {.kind = FormulaError::Kind::kUnknownVariable,
             .clause = clause,
             .position = position}
        );
      } else if (
          std::ranges::contains(
              literals.begin(),
              literals.begin() + static_cast<std::ptrdiff_t>(position),
              literal
          )
      ) {
        errors.push_back(
            {.kind = FormulaError::Kind::kRepeatedLiteral,
             .clause = clause,
             .position = position}
        );
      }
    }
  }
  if (!errors.empty()) return std::unexpected(std::move(errors));
  return Formula(variables, std::move(clauses));
}

std::expected<Model, FalseClause> Check(
    const Formula& formula,
    Assignment assignment
) {
  const auto clauses = formula.clauses();
  const auto unsatisfied =
      std::ranges::find_if_not(clauses, [&](const Clause& clause) {
        return std::ranges::any_of(clause, [&](Literal literal) {
          return assignment.Satisfies(literal);
        });
      });
  if (unsatisfied != clauses.end()) {
    return std::unexpected(
        FalseClause{
            .clause = static_cast<std::size_t>(unsatisfied - clauses.begin())
        }
    );
  }
  return Model(std::move(assignment));
}

}  // namespace sat
