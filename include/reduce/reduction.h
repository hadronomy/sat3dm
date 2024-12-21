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
 * The sizes of the instance that Reduce() makes.
 *
 * The counts use 64 bits so they cover instances beyond the limit of
 * Reduce(). If a count exceeds the largest unsigned 64-bit value, it takes
 * that value.
 */
struct Size {
  /** The size of each of $`W`$, $`X`$, and $`Y`$: $`2mn`$. */
  std::uint64_t q;
  /** The number of truth-setting triples, $`2mn`$. */
  std::uint64_t truth;
  /** The number of clause triples, $`3m`$. */
  std::uint64_t satisfaction;
  /** The number of garbage triples, $`2m^2n(n-1)`$. */
  std::uint64_t garbage;

  /** @return The number of triples, $`|M| = 2mn + 3m + 2m^2n(n-1)`$. */
  [[nodiscard]] std::uint64_t Triples() const;
};

/**
 * Counts the elements and triples of the instance for a formula, without
 * making the instance.
 *
 * @param formula The formula to measure.
 * @return The sizes of the instance that Reduce() makes from @p formula.
 */
[[nodiscard]] Size Measure(const sat::Formula& formula);

/**
 * A triple of the ring of a variable.
 *
 * If #value is true, the triple is
 * $`T_i^{\mathsf{t}}[j] = (\bar{u}_i[j], a_i[j], b_i[j])`$. Otherwise it is
 * $`T_i^{\mathsf{f}}[j] = (u_i[j], a_i[j+1], b_i[j])`$, with $`j+1`$
 * taken modulo $`m`$. A matching uses all of $`T_i^{\mathsf{t}}`$ or all
 * of $`T_i^{\mathsf{f}}`$.
 */
struct TruthTriple {
  /** The variable index, starting at 0. */
  std::uint32_t i;
  /** The clause index, starting at 0. */
  std::uint32_t j;
  /**
   * True for $`T_i^{\mathsf{t}}[j]`$, and false for
   * $`T_i^{\mathsf{f}}[j]`$.
   */
  bool value;
};

/**
 * The triple $`(\mathit{tip}, s_1[j], s_2[j])`$ for one literal of clause
 * $`c_j`$.
 */
struct ClauseTriple {
  /** The clause index, starting at 0. */
  std::uint32_t j;
  /** The position of the literal in the clause, from 0 to 2. */
  std::uint32_t position;
};

/**
 * A triple $`(\mathit{tip}, g_1[k], g_2[k])`$ for garbage pair $`k`$ and
 * one tip.
 */
struct GarbageTriple {
  /** The index of the garbage pair, starting at 0. */
  std::uint32_t k;
  /** The tip that the triple covers. */
  dm::W tip;
};

/** The role of a triple in $`M`$. */
using TripleRole = std::variant<TruthTriple, ClauseTriple, GarbageTriple>;

/** The size of an instance that exceeds a triple limit. */
struct TooLarge {
  /** The measured size of the instance. */
  Size size;
  /** The value of max_triples that the caller gives to Reduce(). */
  std::uint64_t limit;
};

/**
 * A formula, its 3DM instance, and the maps between satisfying assignments
 * and matchings.
 *
 * The order of the triples gives the role of each triple ID.
 *
 * | ID                        | Triple                               |
 * |---------------------------|--------------------------------------|
 * | $`2(im + j)`$           | $`T_i^{\mathsf{t}}[j]`$            |
 * | $`2(im + j) + 1`$       | $`T_i^{\mathsf{f}}[j]`$            |
 * | $`2mn + 3j + p`$        | literal $`p`$ of clause $`c_j`$  |
 * | $`2mn + 3m + 2mnk + w`$ | garbage pair $`k`$ and tip $`w`$ |
 */
class Reduction {
 public:
  // NOLINTBEGIN(readability-identifier-naming): Google style accessors.
  /** @return The formula that the instance comes from. */
  [[nodiscard]] const sat::Formula& formula() const { return formula_; }

  /** @return The names of the elements of the instance. */
  [[nodiscard]] const Layout& layout() const { return layout_; }

  /** @return The 3DM instance. */
  [[nodiscard]] const dm::Instance& instance() const { return instance_; }

  // NOLINTEND(readability-identifier-naming)

  /**
   * Finds the role of a triple from its ID.
   *
   * @param id A triple ID below $`|M|`$.
   * @return The gadget of the triple and its position in that gadget.
   */
  [[nodiscard]] TripleRole Role(dm::TripleId id) const;

  /**
   * Builds a matching from a satisfying assignment.
   *
   * The matching uses $`T_i^{\mathsf{t}}`$ for each true $`u_i`$ and
   * $`T_i^{\mathsf{f}}`$ for each false $`u_i`$. These triples leave the
   * tips of true literals free. Each clause triple covers
   * the tip of the first true literal in its clause. The garbage triples
   * cover the remaining free tips in the order of $`W`$.
   *
   * @param model A satisfying assignment of formula().
   * @return A matching of instance(), which dm::Check() accepts.
   */
  [[nodiscard]] dm::Matching Forward(const sat::Model& model) const;

  /**
   * Builds a satisfying assignment from a matching.
   *
   * Sets $`u_i`$ to true if the matching uses $`T_i^{\mathsf{t}}`$. If
   * the formula has no clauses, all variables stay false.
   *
   * @param matching A matching of instance().
   * @return An assignment that sat::Check() accepts.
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
 * Makes the 3DM instance of Garey and Johnson for a formula.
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
 * The formula is satisfiable if and only if the instance has a matching.
 *
 * @param formula The formula to reduce.
 * @param max_triples The largest number of triples to make.
 * @return The reduction or TooLarge if the number of triples exceeds
 *     @p max_triples or $`2^{32} - 1`$.
 */
[[nodiscard]] std::expected<Reduction, TooLarge> Reduce(
    const sat::Formula& formula,
    std::uint64_t max_triples
);

}  // namespace reduce

#endif  // SAT3DM_REDUCE_REDUCTION_H_
