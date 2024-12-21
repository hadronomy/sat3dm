#ifndef SAT3DM_REDUCE_REDUCTION_H_
#define SAT3DM_REDUCE_REDUCTION_H_

#include <cstdint>
#include <expected>
#include <utility>
#include <variant>

#include "dm/instance.h"
#include "reduce/layout.h"
#include "sat/formula.h"

namespace reduce {

/**
 * Counts the elements in one set of a 3DM instance and the triples in each
 * group. If a count exceeds the largest unsigned 64-bit value, its field
 * holds that maximum. The total from Triples() saturates at the same value.
 *
 * In the formulas, $`n`$ is the number of variables and $`m`$ is the number
 * of clauses.
 */
struct Size {
  /** The number of elements in each of $`W`$, $`X`$, and $`Y`$, $`2mn`$. */
  std::uint64_t q;
  /** The number of truth-setting triples, $`2mn`$. */
  std::uint64_t truth;
  /** The number of clause triples, $`3m`$. */
  std::uint64_t satisfaction;
  /** The number of garbage triples, $`2m^2n(n-1)`$. */
  std::uint64_t garbage;

  /**
   * @return The sum of the three triple counts, or the largest unsigned
   *     64-bit value if the sum exceeds that maximum.
   */
  [[nodiscard]] std::uint64_t Triples() const;
};

/**
 * Counts the elements per set and the triples per group for a formula.
 * Call this before Reduce() to get the counts even if the triple limit
 * prevents construction of the instance.
 *
 * @param formula The 3SAT formula to measure.
 * @return The counts, capped at the largest unsigned 64-bit value.
 */
[[nodiscard]] Size Measure(const sat::Formula& formula);

/**
 * Identifies a truth-setting triple by the variable, clause index, and
 * truth value it sets. A matching must cover each core element once, so it
 * uses either all the true triples or all the false triples of a nonempty
 * ring, the cyclic pattern of core elements for one variable.
 *
 * A tip in $`W`$ represents one literal at one clause index. The true
 * triple takes the negative tip, so it leaves the positive tip free for
 * clauses. The false triple takes the positive tip and links to the next
 * $`a_i`$ core element. At the last clause index, that link wraps around.
 *
 * The core elements $`a_i[j]`$ and $`b_i[j]`$ belong to $`X`$ and $`Y`$.
 * With $`m`$ clauses and indices from 0, the triples are as follows.
 *
 * ```math
 * \begin{aligned}
 *      T_i^{\mathsf{t}}[j] &= (\bar{u}_i[j], a_i[j], b_i[j])
 *   \\ T_i^{\mathsf{f}}[j] &= (u_i[j], a_i[j+1], b_i[j]),
 *                           \qquad a_i[m] = a_i[0]
 * \end{aligned}
 * ```
 */
struct TruthTriple {
  /** The variable index, starting at 0. */
  std::uint32_t i;
  /** The clause index, starting at 0. */
  std::uint32_t j;
  /** The truth value this triple sets for the variable. */
  bool value;
};

/**
 * Identifies a clause triple by its clause and literal position. The
 * triple contains that literal's tip, its copy in $`W`$ at the clause
 * index $`j`$. The other two elements form the clause pair, $`s_1[j]`$ in
 * $`X`$ and $`s_2[j]`$ in $`Y`$. The three clause triples share this pair,
 * so a matching needs to select exactly one of them.
 */
struct ClauseTriple {
  /** The clause index, starting at 0. */
  std::uint32_t j;
  /** The position of the literal in the clause, from 0 to 2. */
  std::uint32_t position;
};

/**
 * Identifies a garbage triple by its tip and garbage pair. The tip is an
 * element of $`W`$ that represents a literal at one clause index. The
 * garbage pair contains $`g_1[k]`$ in $`X`$ and $`g_2[k]`$ in $`Y`$. The
 * garbage-collection gadget has a triple for this pair with every tip.
 */
struct GarbageTriple {
  /** The index of the garbage pair, starting at 0. */
  std::uint32_t k;
  /** The element of $`W`$ that this triple covers if selected. */
  dm::W tip;
};

/** The data that identifies the role of a triple in the reduction. */
using TripleRole = std::variant<TruthTriple, ClauseTriple, GarbageTriple>;

/**
 * Reports the counts for a reduction that exceeds its effective triple
 * limit. Reduce() compares the count with both the caller's limit and the
 * maximum for the construction.
 */
struct TooLarge {
  /** The counts for the instance that would result from the construction. */
  Size size;
  /** The caller's requested limit, even if the construction caps it. */
  std::uint64_t limit;
};

/**
 * Holds a 3SAT formula and its 3DM instance. Forward() builds a matching
 * from a satisfying assignment, and Backward() reads a satisfying
 * assignment from a verified matching.
 *
 * The triple order lets Role() decode an ID without looking up the triple.
 * Let $`n`$ and $`m`$ be the variable and clause counts. The variable index
 * is $`i`$, the clause index is $`j`$, and the literal position in a clause
 * is $`p`$. For a garbage triple, $`k`$ is the garbage pair index and $`w`$
 * is the tip index in $`W`$. All indices and triple IDs start at 0.
 *
 * | Triple ID               | Role                          |
 * |-------------------------|-------------------------------|
 * | $`2(im + j)`$           | True triple for $`i, j`$      |
 * | $`2(im + j) + 1`$       | False triple for $`i, j`$     |
 * | $`2mn + 3j + p`$        | Literal $`p`$ of clause $`j`$ |
 * | $`2mn + 3m + 2mnk + w`$ | Garbage pair $`k`$, tip $`w`$ |
 */
class Reduction {
 public:
  // NOLINTBEGIN(readability-identifier-naming): Google style accessors.
  /** @return A reference to the formula owned by this reduction. */
  [[nodiscard]] const sat::Formula& formula() const { return formula_; }

  /** @return A reference to the layout owned by this reduction. */
  [[nodiscard]] const Layout& layout() const { return layout_; }

  /** @return A reference to the 3DM instance owned by this reduction. */
  [[nodiscard]] const dm::Instance& instance() const { return instance_; }

  // NOLINTEND(readability-identifier-naming)

  /**
   * Decodes the role of a triple from its 0-based ID.
   *
   * @param id A triple ID below the number of triples in instance().
   * @return A variant with the fields of TruthTriple, ClauseTriple, or
   *     GarbageTriple, according to the triple's role.
   */
  [[nodiscard]] TripleRole Role(dm::TripleId id) const;

  /**
   * Builds a matching, a selection of triples that covers every element
   * once, from a satisfying assignment to this reduction's formula.
   *
   * For each variable, the map takes the truth-setting triples for its
   * assigned value. They leave the tips of true literals free. Since every
   * clause has a true literal, the map takes the clause triple for the
   * first true literal in that clause.
   * It takes the remaining free tips in $`W`$ index order and uses the next
   * garbage pair for each tip.
   *
   * @param model An assignment that passed sat::Check() for this
   *     reduction's formula.
   * @return A list of triple IDs that passes dm::Check() for instance().
   */
  [[nodiscard]] dm::Matching Forward(const sat::Model& model) const;

  /**
   * Reads a satisfying assignment from a matching of this reduction's
   * instance.
   *
   * For each variable, the map reads its value from its truth-setting
   * triple at clause index 0. If there are no clauses, the map assigns
   * false to every variable.
   *
   * @param matching A matching that passed dm::Check() for instance().
   * @return The assignment itself, which passes sat::Check() for formula().
   */
  [[nodiscard]] sat::Assignment Backward(
      const dm::VerifiedMatching& matching
  ) const;

 private:
  Reduction(sat::Formula formula, dm::Instance instance)
      : formula_(std::move(formula)),
        layout_(
            formula_.variables(),
            static_cast<std::uint32_t>(formula_.clauses().size())
        ),
        instance_(std::move(instance)) {}

  friend std::expected<Reduction, TooLarge> Reduce(
      const sat::Formula& formula,
      std::uint64_t max_triples
  );

  [[nodiscard]] bool IsFree(dm::W tip, const sat::Assignment& values) const;

  sat::Formula formula_;
  Layout layout_;
  dm::Instance instance_;
};

/**
 * Builds a 3DM instance that has a matching exactly when the formula has a
 * satisfying assignment. A matching covers every element once with the
 * selected triples. The function measures the triple count before it builds
 * the instance. The solver has its own limit on node indices.
 *
 * Theorem 3.2 of Garey and Johnson uses gadgets, groups of triples that
 * impose constraints on a matching. If there are clauses, a truth-setting
 * gadget forces one value for each variable. It leaves free the tips that
 * represent true literals at each clause index. The satisfaction-testing
 * gadget for each clause requires the matching to use one of those free
 * tips, so the clause is true.
 *
 * To cover the remaining free tips, a single garbage-collection gadget
 * $`G`$ contains a triple for each combination of a garbage pair and a
 * tip. A garbage pair contains one element from each of $`X`$ and $`Y`$.
 * If there are no clauses, the instance is empty and the empty selection
 * is a matching.
 *
 * With $`n`$ variables, $`m`$ clauses, and indices from 0, the triples are
 * as follows.
 *
 * ```math
 * \begin{aligned}
 *      T_i^{\mathsf{t}} &= \{ (\bar{u}_i[j], a_i[j], b_i[j]) : 0 \le j < m \}
 *   \\ T_i^{\mathsf{f}} &= \{ (u_i[j], a_i[j+1], b_i[j]) : 0 \le j < m \},
 *                       \qquad a_i[m] = a_i[0]
 *   \\ C_j &= \{ (u_i[j], s_1[j], s_2[j]) : u_i \in c_j \}
 *   \\     &\cup \{ (\bar{u}_i[j], s_1[j], s_2[j]) : \bar{u}_i \in c_j \}
 *   \\ G   &= \{ (u_i[j], g_1[k], g_2[k]),
 *              (\bar{u}_i[j], g_1[k], g_2[k]) :
 *   \\     &\qquad 0 \le i < n,\ 0 \le j < m,\ 0 \le k < m(n-1) \}
 * \end{aligned}
 * ```
 *
 * @param formula The 3SAT formula to reduce. Each clause contains three
 *     distinct literals, each a variable or its negation.
 * @param max_triples The caller's triple limit for the construction.
 * @return The reduction, or TooLarge if the triple count exceeds the lesser
 *     of @p max_triples and $`2^{32} - 1`$.
 * @see TruthTriple, ClauseTriple, GarbageTriple
 * @see dm::Solve() for the solver's separate limit on node indices.
 * @see @ref index "The project guide" for the proof.
 */
[[nodiscard]] std::expected<Reduction, TooLarge> Reduce(
    const sat::Formula& formula,
    std::uint64_t max_triples
);

}  // namespace reduce

#endif  // SAT3DM_REDUCE_REDUCTION_H_
