#ifndef SAT3DM_REDUCE_LAYOUT_H_
#define SAT3DM_REDUCE_LAYOUT_H_

#include <cstdint>
#include <variant>

#include "dm/instance.h"
#include "sat/formula.h"

/**
 * The construction of Garey and Johnson for the reduction from 3SAT to 3DM.
 *
 * > M. R. Garey and D. S. Johnson, *Computers and Intractability: A Guide to
 * > the Theory of NP-Completeness*, W. H. Freeman, 1979. Section 3.1.2,
 * > Theorem 3.2.
 */
namespace reduce {

/**
 * A copy of a literal for clause $`j`$. The tip is $`u_i[j]`$ or, if
 * #negated is true, $`\bar{u}_i[j]`$.
 */
struct Tip {
  /** The variable index, starting at 0. */
  std::uint32_t i;
  /** The clause index, starting at 0. */
  std::uint32_t j;
  /** True for the tip $`\bar{u}_i[j]`$ of the negative literal. */
  bool negated;
};

/**
 * The element $`a_i[j]`$ of $`X`$ or $`b_i[j]`$ of $`Y`$, in the ring
 * of $`u_i`$.
 */
struct Core {
  /** The variable index, starting at 0. */
  std::uint32_t i;
  /** The clause index, starting at 0. */
  std::uint32_t j;
};

/**
 * The element $`s_1[j]`$ of $`X`$ or $`s_2[j]`$ of $`Y`$. Only the
 * triples of clause $`c_j`$ cover these elements.
 */
struct ClausePart {
  /** The clause index, starting at 0. */
  std::uint32_t j;
};

/**
 * The element $`g_1[k]`$ of $`X`$ or $`g_2[k]`$ of $`Y`$ in garbage
 * pair $`k`$.
 */
struct GarbagePart {
  /** The index of the garbage pair, starting at 0. */
  std::uint32_t k;
};

/**
 * The role of an element of $`X`$ or $`Y`$. $`X`$ and $`Y`$ share one
 * layout.
 */
using CoreRole = std::variant<Core, ClausePart, GarbagePart>;

/**
 * The elements $`u_i[j]`$ or $`\bar{u}_i[j]`$ of $`W`$, written
 * `l.u[i, j]` and `l.not_u[i, j]`.
 */
template <bool Negated>
class TipNames {
 public:
  /** @param m The number of clauses. */
  explicit TipNames(std::uint32_t m) : m_(m) {}

  /**
   * Names one tip.
   *
   * @param i The variable index, below $`n`$.
   * @param j The clause index, below $`m`$.
   * @return The tip $`u_i[j]`$ if @p Negated is false, or
   *     $`\bar{u}_i[j]`$ if it is true.
   */
  [[nodiscard]] dm::W operator[](std::uint32_t i, std::uint32_t j) const {
    return dm::W{2 * (i * m_ + j) + (Negated ? 1U : 0U)};
  }

 private:
  std::uint32_t m_;
};

/** The core elements $`a_i[j]`$ of $`X`$ or $`b_i[j]`$ of $`Y`$. */
template <typename Element>
class CoreNames {
 public:
  /** @param m The number of clauses. */
  explicit CoreNames(std::uint32_t m) : m_(m) {}

  /**
   * Names one core element.
   *
   * @param i The variable index, below $`n`$.
   * @param j The clause index, below $`m`$.
   * @return The element $`a_i[j]`$ or $`b_i[j]`$.
   */
  [[nodiscard]] Element operator[](std::uint32_t i, std::uint32_t j) const {
    return Element{i * m_ + j};
  }

 private:
  std::uint32_t m_;
};

/**
 * The clause elements $`s_1[j]`$ or $`s_2[j]`$, or the garbage elements
 * $`g_1[k]`$ or $`g_2[k]`$.
 */
template <typename Element>
class PartNames {
 public:
  /** @param first The offset of the first element in its set. */
  explicit PartNames(std::uint32_t first) : first_(first) {}

  /**
   * Names one element.
   *
   * @param index The clause index $`j`$ or the garbage pair index $`k`$.
   * @return The element $`s_1[j]`$, $`s_2[j]`$, $`g_1[k]`$, or
   *     $`g_2[k]`$.
   */
  [[nodiscard]] Element operator[](std::uint32_t index) const {
    return Element{first_ + index};
  }

 private:
  std::uint32_t first_;
};

/**
 * Names the elements that `Reduce` makes for a formula with $`n`$ variables
 * and $`m`$ clauses, in the notation of Garey and Johnson. The indices
 * $`i`$, $`j`$, and $`k`$ start at 0.
 *
 * $`W`$ holds the $`2mn`$ tips. $`X`$ and $`Y`$ each hold the
 * $`mn`$ core elements, then the $`m`$ clause elements, then the
 * $`m(n-1)`$ garbage elements:
 *
 * ```math
 * \begin{aligned}
 *      u_i[j]       &= 2(im + j)     & a_i[j] &= b_i[j] = im + j
 *   \\ \bar{u}_i[j] &= 2(im + j) + 1 & s_1[j] &= s_2[j] = nm + j
 *   \\              &                & g_1[k] &= g_2[k] = nm + m + k
 * \end{aligned}
 * ```
 *
 * Use `l.a[i, j]`, `l.not_u[i, j]`, or `l.g1[k]` to get an element by name.
 */
class Layout {
 public:
  /**
   * Makes the names for a formula.
   *
   * @param n The number of variables.
   * @param m The number of clauses.
   */
  Layout(std::uint32_t n, std::uint32_t m);

  // NOLINTBEGIN(readability-identifier-naming): Names from Garey and Johnson.
  /** The tips $`u_i[j]`$. */
  const TipNames<false> u;
  /** The tips $`\bar{u}_i[j]`$. */
  const TipNames<true> not_u;
  /** The core elements $`a_i[j]`$ of $`X`$. */
  const CoreNames<dm::X> a;
  /** The core elements $`b_i[j]`$ of $`Y`$. */
  const CoreNames<dm::Y> b;
  /** The clause elements $`s_1[j]`$ of $`X`$. */
  const PartNames<dm::X> s1;
  /** The clause elements $`s_2[j]`$ of $`Y`$. */
  const PartNames<dm::Y> s2;
  /** The garbage elements $`g_1[k]`$ of $`X`$. */
  const PartNames<dm::X> g1;
  /** The garbage elements $`g_2[k]`$ of $`Y`$. */
  const PartNames<dm::Y> g2;

  /** @return The number of variables, $`n`$. */
  [[nodiscard]] std::uint32_t n() const { return n_; }

  /** @return The number of clauses, $`m`$. */
  [[nodiscard]] std::uint32_t m() const { return m_; }

  /** @return The size of each of $`W`$, $`X`$, and $`Y`$: $`2mn`$. */
  [[nodiscard]] std::uint32_t q() const { return 2 * n_ * m_; }

  // NOLINTEND(readability-identifier-naming)

  /**
   * @return The number of garbage pairs: $`m(n-1)`$ if $`n`$ is positive,
   *     and 0 otherwise.
   */
  [[nodiscard]] std::uint32_t GarbagePairs() const;

  /**
   * Finds the tip of a literal.
   *
   * @param literal The literal $`u_i`$ or $`\bar{u}_i`$.
   * @param j The clause index, below $`m`$.
   * @return The tip $`u_i[j]`$ or $`\bar{u}_i[j]`$.
   */
  [[nodiscard]] dm::W TipOf(sat::Literal literal, std::uint32_t j) const;

  /**
   * Finds the next clause in a ring of $`m`$ clauses.
   *
   * @param j A clause index below $`m`$.
   * @return The index $`j + 1`$, or 0 when @p j is the last index in the
   *     ring of $`u_i`$.
   */
  [[nodiscard]] std::uint32_t Next(std::uint32_t j) const;

  /**
   * @param w An element with an index below q().
   * @return The variable index, clause index, and sign of tip @p w.
   */
  [[nodiscard]] Tip Role(dm::W w) const;

  /**
   * @param x An element with an index below q().
   * @return The role and indices of @p x.
   */
  [[nodiscard]] CoreRole Role(dm::X x) const;

  /**
   * @param y An element with an index below q().
   * @return The role and indices of @p y.
   */
  [[nodiscard]] CoreRole Role(dm::Y y) const;

 private:
  [[nodiscard]] CoreRole CoreRoleOf(std::uint32_t index) const;

  std::uint32_t n_;
  std::uint32_t m_;
};

}  // namespace reduce

#endif  // SAT3DM_REDUCE_LAYOUT_H_
