#ifndef SAT3DM_SAT_FORMULA_H_
#define SAT3DM_SAT_FORMULA_H_

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <utility>
#include <vector>

/**
 * Defines 3SAT formulas and checks assignments for them.
 * An assignment gives each variable a true or false value. It satisfies
 * the formula if at least one literal is true in each clause. A literal is
 * a variable or its negation, and each clause has three distinct literals.
 */
namespace sat {

/** A variable, identified by its index starting at 0. */
enum class Variable : std::uint32_t {};

/**
 * A variable or its negation.
 *
 * The MiniSat encoding stores the variable index in the upper 31 bits.
 * The low bit holds the sign, with 1 for the negation and 0 for the variable.
 */
class Literal {
 public:
  /**
   * Makes a literal from a variable and a sign.
   *
   * @param variable The variable. Its 0-based index must fit in 31 bits.
   * @param negated True for the negation. False for the variable itself.
   */
  constexpr Literal(Variable variable, bool negated)
      : code_((std::to_underlying(variable) << 1U) | (negated ? 1U : 0U)) {}

  // NOLINTBEGIN(readability-identifier-naming): Google style accessors.
  /** @return The variable, identified by its 0-based index. */
  [[nodiscard]] constexpr Variable variable() const {
    return Variable{code_ >> 1U};
  }

  /** @return True if the literal is the negation of its variable. */
  [[nodiscard]] constexpr bool negated() const { return (code_ & 1U) != 0; }

  // NOLINTEND(readability-identifier-naming)

  /**
   * Flips the sign. For example, `~literal` is positive if `literal` is
   * negative.
   *
   * @return A literal with the same variable and the opposite sign.
   */
  [[nodiscard]] constexpr Literal operator~() const {
    return Literal(variable(), !negated());
  }

  /** Returns true if both literals have the same variable index and sign. */
  friend constexpr bool operator==(Literal, Literal) = default;

 private:
  std::uint32_t code_;
};

/**
 * Holds three literals in order. A clause is true if any literal is true.
 * Formula::Make() checks that the three literals are distinct and use declared
 * variables.
 */
using Clause = std::array<Literal, 3>;

/** Identifies a literal that Formula::Make() rejects and gives the reason. */
struct FormulaError {
  /** Reasons that Formula::Make() can reject a literal. */
  enum class Kind {
    /** The variable index is at or above the declared variable count. */
    kUnknownVariable,
    /** The same literal occurs earlier in the clause. */
    kRepeatedLiteral,
  };

  /** The reason for rejection at this position. */
  Kind kind;
  /** The index of the clause, from 0. */
  std::size_t clause;
  /** The literal position, from 0 to 2. For a repeat, the later position. */
  std::size_t position;
};

/**
 * Holds a declared variable count and an ordered list of 3SAT clauses.
 *
 * Each clause has three distinct literals with variable indices below
 * variables(). A variable and its negation count as distinct literals.
 */
class Formula {
 public:
  /**
   * Makes a formula from clauses with valid variables and distinct literals.
   *
   * The call below accepts both signs of variable 0 in the same clause.
   *
   * ```cpp
   * using sat::Literal, sat::Variable;
   * const Literal u0(Variable{0}, false);
   * const Literal u1(Variable{1}, false);
   * const auto formula = sat::Formula::Make(2, {{u0, ~u0, u1}});
   * const auto count = formula.value().clauses().size();  // 1
   * ```
   *
   * @param variables The declared variable count, including unused variables.
   * @param clauses The clauses in input order.
   * @return The formula or one FormulaError per invalid literal position,
   *     in clause and literal order. An unknown variable takes precedence over
   *     a repeat at the same position.
   */
  [[nodiscard]] static std::expected<Formula, std::vector<FormulaError>> Make(
      std::uint32_t variables,
      std::vector<Clause> clauses
  );

  // NOLINTBEGIN(readability-identifier-naming): Google style accessors.
  /** @return The declared variable count, including unused variables. */
  [[nodiscard]] std::uint32_t variables() const { return variables_; }

  /**
   * @return A view into this formula's storage, in the order given to Make().
   */
  [[nodiscard]] std::span<const Clause> clauses() const { return clauses_; }

  // NOLINTEND(readability-identifier-naming)

 private:
  Formula(std::uint32_t variables, std::vector<Clause> clauses)
      : variables_(variables), clauses_(std::move(clauses)) {}

  std::uint32_t variables_;
  std::vector<Clause> clauses_;
};

/** Stores one true or false value per variable, by its 0-based index. */
class Assignment {
 public:
  /**
   * Makes an assignment that sets every variable to false.
   *
   * @param variables The number of variables.
   */
  explicit Assignment(std::uint32_t variables) : values_(variables, false) {}

  /** @return The number of variables. */
  [[nodiscard]] std::uint32_t Size() const {
    return static_cast<std::uint32_t>(values_.size());
  }

  /**
   * Reads the truth value at a variable index.
   *
   * @param variable A variable with an index below Size().
   * @return The stored value, true or false.
   */
  [[nodiscard]] bool operator[](Variable variable) const {
    return values_[std::to_underlying(variable)];
  }

  /**
   * Sets one variable to true or false.
   *
   * @param variable A variable with an index below Size().
   * @param value The new value of @p variable.
   */
  void Set(Variable variable, bool value) {
    values_[std::to_underlying(variable)] = value;
  }

  /**
   * Reads the variable's truth value and flips it for a negative literal.
   *
   * @param literal A literal with a variable index below Size().
   * @return True if the assignment makes @p literal true.
   */
  [[nodiscard]] bool Satisfies(Literal literal) const {
    return (*this)[literal.variable()] != literal.negated();
  }

 private:
  std::vector<bool> values_;
};

/** Identifies the first false clause in the formula's clause order. */
struct FalseClause {
  /** The index of the clause, from 0. */
  std::size_t clause;
};

/**
 * A satisfying assignment for the formula that Check() examines.
 *
 * A model stores the assignment. The caller must keep track of the formula
 * and use the model with that formula.
 */
class Model {
 public:
  /** @return A reference to the assignment stored in this model. */
  // NOLINTNEXTLINE(readability-identifier-naming): Google style accessor.
  [[nodiscard]] const Assignment& assignment() const { return assignment_; }

 private:
  explicit Model(Assignment assignment) : assignment_(std::move(assignment)) {}

  friend std::expected<Model, FalseClause> Check(
      const Formula& formula,
      Assignment assignment
  );

  Assignment assignment_;
};

/**
 * Checks that an assignment makes every clause of a formula true.
 * A clause is true if at least one of its literals is true. If the formula
 * has no clauses, the check succeeds.
 *
 * @param formula The formula to evaluate.
 * @param assignment An assignment with one value per variable of @p formula.
 * @return A Model for @p formula or the 0-based index of the first false
 *     clause in formula order, in a FalseClause.
 */
[[nodiscard]] std::expected<Model, FalseClause> Check(
    const Formula& formula,
    Assignment assignment
);

}  // namespace sat

#endif  // SAT3DM_SAT_FORMULA_H_
