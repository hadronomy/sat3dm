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
 * 3SAT formulas and their truth assignments. sat::Check() determines whether
 * an assignment satisfies a formula.
 */
namespace sat {

/** A variable $`u_i`$, numbered from 0. */
enum class Variable : std::uint32_t {};

/**
 * A variable or its negation.
 *
 * The encoding `2i + negated` follows MiniSat. A literal and its negation
 * differ only in the least significant bit.
 */
class Literal {
 public:
  /**
   * Makes the literal $`u_i`$ or $`\bar{u}_i`$.
   *
   * @param variable The variable $`u_i`$.
   * @param negated True for $`\bar{u}_i`$.
   */
  constexpr Literal(Variable variable, bool negated)
      : code_((std::to_underlying(variable) << 1U) | (negated ? 1U : 0U)) {}

  // NOLINTBEGIN(readability-identifier-naming): Google style accessors.
  /** @return The variable of the literal. */
  [[nodiscard]] constexpr Variable variable() const {
    return Variable{code_ >> 1U};
  }

  /** @return True if the literal is the negation of its variable. */
  [[nodiscard]] constexpr bool negated() const { return (code_ & 1U) != 0; }

  // NOLINTEND(readability-identifier-naming)

  /**
   * @return The negation of the literal: $`\bar{u}_i`$ for $`u_i`$, or
   *     $`u_i`$ for $`\bar{u}_i`$.
   */
  [[nodiscard]] constexpr Literal operator~() const {
    return Literal(variable(), !negated());
  }

  /** Compares the variables and the signs. */
  friend constexpr bool operator==(Literal, Literal) = default;

 private:
  std::uint32_t code_;
};

/** Three distinct literals, as Garey and Johnson define a 3SAT clause. */
using Clause = std::array<Literal, 3>;

/** Why Formula::Make() rejected one literal. */
struct FormulaError {
  /** The rule that the literal breaks. */
  enum class Kind {
    /** The literal names a variable that the formula does not have. */
    kUnknownVariable,
    /** The same literal occurs earlier in the clause. */
    kRepeatedLiteral,
  };

  /** The rule that the literal breaks. */
  Kind kind;
  /** The index of the clause, from 0. */
  std::size_t clause;
  /** The position of the literal in its clause, from 0 to 2. */
  std::size_t position;
};

/**
 * An instance of 3SAT with variables $`u_0, \dots, u_{n-1}`$ and clauses over
 * them.
 *
 * A variable and its negation count as distinct literals.
 *
 * @invariant Each literal has a variable index below variables(). Each
 *     clause contains three distinct literals.
 */
class Formula {
 public:
  /**
   * Makes a formula from clauses with valid variables and distinct literals.
   *
   * @code{.cpp}
   * using sat::Literal, sat::Variable;
   * const Literal u0(Variable{0}, false);
   * const Literal u1(Variable{1}, false);
   * const Literal u2(Variable{2}, false);
   * auto formula = sat::Formula::Make(3, {{u0, ~u1, u2}, {~u0, u1, u2}});
   * @endcode
   *
   * @param variables The number of variables, $`n`$.
   * @param clauses The clauses, in order.
   * @return The formula or one FormulaError per invalid literal, in clause
   *     and literal order.
   */
  [[nodiscard]] static std::expected<Formula, std::vector<FormulaError>> Make(
      std::uint32_t variables,
      std::vector<Clause> clauses
  );

  // NOLINTBEGIN(readability-identifier-naming): Google style accessors.
  /** @return The number of variables, $`n`$. */
  [[nodiscard]] std::uint32_t variables() const { return variables_; }

  /**
   * @return The $`m`$ clauses in the order that the caller gives to Make().
   */
  [[nodiscard]] std::span<const Clause> clauses() const { return clauses_; }

  // NOLINTEND(readability-identifier-naming)

 private:
  Formula(std::uint32_t variables, std::vector<Clause> clauses)
      : variables_(variables), clauses_(std::move(clauses)) {}

  std::uint32_t variables_;
  std::vector<Clause> clauses_;
};

/** A truth value for each variable. All values start at false. */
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
   * Reads one value.
   *
   * @param variable A variable with an index below Size().
   * @return The value of @p variable.
   */
  [[nodiscard]] bool operator[](Variable variable) const {
    return values_[std::to_underlying(variable)];
  }

  /**
   * Changes one value.
   *
   * @param variable A variable with an index below Size().
   * @param value The new value of @p variable.
   */
  void Set(Variable variable, bool value) {
    values_[std::to_underlying(variable)] = value;
  }

  /**
   * Evaluates a literal.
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

/** The first clause that an assignment does not satisfy. */
struct FalseClause {
  /** The index of the clause, from 0. */
  std::size_t clause;
};

/**
 * An assignment that satisfies the formula that Check() examines.
 *
 * Callers must use this model with that formula.
 */
class Model {
 public:
  /** @return The satisfying assignment. */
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
 *
 * @param formula The formula to evaluate.
 * @param assignment One value for each variable of @p formula.
 * @return The assignment as a Model, or the first clause whose three literals
 *     are false.
 */
[[nodiscard]] std::expected<Model, FalseClause> Check(
    const Formula& formula,
    Assignment assignment
);

}  // namespace sat

#endif  // SAT3DM_SAT_FORMULA_H_
