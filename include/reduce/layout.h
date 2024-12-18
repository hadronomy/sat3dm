#ifndef SAT3DM_REDUCE_LAYOUT_H_
#define SAT3DM_REDUCE_LAYOUT_H_

#include <cstdint>
#include <variant>

#include "dm/instance.h"
#include "sat/formula.h"

/**
 * Builds a three-dimensional matching (3DM) instance from a 3SAT formula.
 * Each clause needs at least one of its three literals to be true.
 * The formula can meet that condition in every clause exactly when the
 * instance has a selection of triples that covers every element once.
 *
 * > M. R. Garey and D. S. Johnson, *Computers and Intractability: A Guide to
 * > the Theory of NP-Completeness*, W. H. Freeman, 1979. Section 3.1.2,
 * > Theorem 3.2.
 */
namespace reduce {

/**
 * Identifies a tip, an element of $`W`$ that represents a literal at one
 * clause index. A literal is a variable or its negation.
 *
 * Each variable has a tip of each sign at every clause index, even where
 * neither literal occurs. The names are $`u_i[j]`$ for the positive tip and
 * $`\bar{u}_i[j]`$ for the negative tip.
 */
struct Tip {
  /** The variable index, starting at 0. */
  std::uint32_t i;
  /** The clause index, starting at 0. */
  std::uint32_t j;
  /** True for a negative literal, false for a positive literal. */
  bool negated;
};

/**
 * Identifies a core element by its variable and clause indices. Its set
 * determines its name, $`a_i[j]`$ in $`X`$ or $`b_i[j]`$ in $`Y`$.
 *
 * A ring is the cyclic pattern of core elements for one variable. At each
 * clause index a choice can use the current or next $`a_i`$ with the current
 * $`b_i`$. Covering each core element once forces a consistent choice around
 * the ring.
 */
struct Core {
  /** The variable index, starting at 0. */
  std::uint32_t i;
  /** The clause index, starting at 0. */
  std::uint32_t j;
};

/**
 * Identifies a clause element by its clause index. The clause pair consists
 * of $`s_1[j]`$ in $`X`$ and $`s_2[j]`$ in $`Y`$. Every triple for that
 * clause contains both, so a matching must select one of those triples.
 */
struct ClausePart {
  /** The clause index, starting at 0. */
  std::uint32_t j;
};

/**
 * Identifies a garbage element by its garbage pair index. A garbage pair
 * consists of $`g_1[k]`$ in $`X`$ and $`g_2[k]`$ in $`Y`$. Together they
 * can cover any tip that earlier choices leave uncovered.
 */
struct GarbagePart {
  /** The index of the garbage pair, starting at 0. */
  std::uint32_t k;
};

/**
 * Identifies an element as a core element, clause element, or garbage
 * element. The same index in $`X`$ and $`Y`$ gives the same role and role
 * indices. The element type determines which set it belongs to.
 */
using CoreRole = std::variant<Core, ClausePart, GarbagePart>;

/**
 * Maps a variable and clause index to a tip, an element of $`W`$ that
 * represents a literal. For a Layout `l`, use `l.u[i, j]` for the variable
 * or `l.not_u[i, j]` for its negation.
 *
 * @tparam Negated True for negative literals, false for positive literals.
 *     This is the sign of the literal, independent of the assignment.
 */
template <bool Negated>
class TipNames {
 public:
  /**
   * Names tips for a fixed sign and clause count.
   *
   * @param m The number of clauses in the layout.
   */
  explicit TipNames(std::uint32_t m) : m_(m) {}

  /**
   * Returns the tip for a variable at a clause index.
   *
   * @param i A 0-based variable index below the layout's variable count.
   * @param j A 0-based clause index below the clause count.
   * @return The index in $`W`$, with the sign set by the template argument.
   */
  [[nodiscard]] dm::W operator[](std::uint32_t i, std::uint32_t j) const {
    return dm::W{2 * (i * m_ + j) + (Negated ? 1U : 0U)};
  }

 private:
  std::uint32_t m_;
};

/**
 * Maps a variable and clause index to a core element in its ring, the cyclic
 * pattern of core elements for that variable.
 *
 * @tparam Element dm::X for the `a` names in a Layout, or dm::Y for `b`.
 */
template <typename Element>
class CoreNames {
 public:
  /**
   * Names core elements in one set for a fixed clause count.
   *
   * @param m The number of clauses in the layout.
   */
  explicit CoreNames(std::uint32_t m) : m_(m) {}

  /**
   * Returns the core element for a variable at a clause index.
   *
   * @param i A 0-based variable index below the layout's variable count.
   * @param j A 0-based clause index below the clause count.
   * @return The core element $`a_i[j]`$ in $`X`$ or $`b_i[j]`$ in $`Y`$.
   */
  [[nodiscard]] Element operator[](std::uint32_t i, std::uint32_t j) const {
    return Element{i * m_ + j};
  }

 private:
  std::uint32_t m_;
};

/**
 * Maps a clause or garbage pair index to an element in one set.
 * Use `s1` and `s2` in a Layout for clause elements, or `g1` and `g2` for
 * garbage elements.
 *
 * @tparam Element dm::X for `s1` or `g1`, or dm::Y for `s2` or `g2`.
 */
template <typename Element>
class PartNames {
 public:
  /**
   * Names elements in one group at a fixed offset.
   *
   * @param first The index of the first element in the group within its set.
   */
  explicit PartNames(std::uint32_t first) : first_(first) {}

  /**
   * Returns an element by adding its group index to the group's offset.
   * This operation does no bounds check.
   *
   * @param index A 0-based index within the group. For clause elements it
   *     must be below the clause count. For garbage elements it must be below
   *     the garbage pair count.
   * @return The indexed clause or garbage element in the selected set.
   */
  [[nodiscard]] Element operator[](std::uint32_t index) const {
    return Element{first_ + index};
  }

 private:
  std::uint32_t first_;
};

/**
 * Maps element names to indices in a reduced 3DM instance and back.
 * For example, `Layout(3, 2).not_u[0, 1]` gives `dm::W{3}`, the negative
 * tip for the first variable at the second clause index. `Role` recovers the
 * variable index, clause index, and sign. All API indices start at 0.
 *
 * For $`n`$ variables and $`m`$ clauses, $`W`$ contains $`2mn`$ tips. Each of
 * $`X`$ and $`Y`$ contains $`mn`$ core elements, $`m`$ clause elements, and
 * $`m(n-1)`$ garbage elements when $`n>0`$. If $`n=0`$, all sets are empty.
 *
 * In the index formulas, $`i`$ is a variable index, $`j`$ is a clause index,
 * and $`k`$ is a garbage pair index. Matching indices in $`X`$ and $`Y`$
 * still identify distinct elements because they belong to different sets.
 *
 * ```math
 * \begin{aligned}
 *      u_i[j]       &= 2(im + j)     & a_i[j] &= b_i[j] = im + j
 *   \\ \bar{u}_i[j] &= 2(im + j) + 1 & s_1[j] &= s_2[j] = nm + j
 *   \\              &                & g_1[k] &= g_2[k] = nm + m + k
 * \end{aligned}
 * ```
 */
class Layout {
 public:
  /**
   * Builds the element layout for the given formula dimensions.
   *
   * @pre $`2mn`$ fits in an unsigned 32-bit integer. If @p n is 0, @p m
   *     must also be 0.
   * @param n The number of variables.
   * @param m The number of clauses.
   */
  Layout(std::uint32_t n, std::uint32_t m);

  // NOLINTBEGIN(readability-identifier-naming): Names from Garey and Johnson.
  /** Looks up positive tips in $`W`$ by variable and clause index. */
  const TipNames<false> u;
  /** Looks up negative tips in $`W`$ by variable and clause index. */
  const TipNames<true> not_u;
  /** Looks up the core elements of $`X`$ by variable and clause index. */
  const CoreNames<dm::X> a;
  /** Looks up the core elements of $`Y`$ by variable and clause index. */
  const CoreNames<dm::Y> b;
  /** Looks up the $`X`$ element of each clause pair by clause index. */
  const PartNames<dm::X> s1;
  /** Looks up the $`Y`$ element of each clause pair by clause index. */
  const PartNames<dm::Y> s2;
  /** Looks up the $`X`$ element of each garbage pair by pair index. */
  const PartNames<dm::X> g1;
  /** Looks up the $`Y`$ element of each garbage pair by pair index. */
  const PartNames<dm::Y> g2;

  /** @return The number of variables, $`n`$. */
  [[nodiscard]] std::uint32_t n() const { return n_; }

  /** @return The number of clauses, $`m`$. */
  [[nodiscard]] std::uint32_t m() const { return m_; }

  /** @return The number of elements per set, $`2mn`$. */
  [[nodiscard]] std::uint32_t q() const { return 2 * n_ * m_; }

  // NOLINTEND(readability-identifier-naming)

  /**
   * @return The number of garbage pairs that cover tips left after truth
   *     setting and satisfaction testing. The count is $`m(n-1)`$ if
   *     $`n>0`$ and 0 otherwise.
   */
  [[nodiscard]] std::uint32_t GarbagePairs() const;

  /**
   * Returns the tip that represents a literal at a given clause index.
   * The tip exists even if the literal does not occur in that clause.
   *
   * @param literal A variable or its negation, with a variable index below n().
   * @param j A 0-based clause index below m().
   * @return The element of $`W`$ with the given indices and sign.
   */
  [[nodiscard]] dm::W TipOf(sat::Literal literal, std::uint32_t j) const;

  /**
   * Advances to the next clause index, wrapping to the first after the last.
   * This links the core elements for each variable in a ring.
   *
   * @param j A 0-based clause index below m(), which must be positive.
   * @return The next clause index, or 0 if @p j is the last one.
   */
  [[nodiscard]] std::uint32_t Next(std::uint32_t j) const;

  /**
   * Reads the literal and clause index represented by a tip.
   *
   * @param w An element of $`W`$ with an index below q().
   * @return The tip's variable index, clause index, and sign.
   */
  [[nodiscard]] Tip Role(dm::W w) const;

  /**
   * Identifies a core element, clause element, or garbage element in $`X`$.
   *
   * @param x An element of $`X`$ with an index below q().
   * @return The element's role and the indices that name it within that role.
   */
  [[nodiscard]] CoreRole Role(dm::X x) const;

  /**
   * Identifies a core element, clause element, or garbage element in $`Y`$.
   *
   * @param y An element of $`Y`$ with an index below q().
   * @return The element's role and the indices that name it within that role.
   */
  [[nodiscard]] CoreRole Role(dm::Y y) const;

 private:
  [[nodiscard]] CoreRole CoreRoleOf(std::uint32_t index) const;

  std::uint32_t n_;
  std::uint32_t m_;
};

}  // namespace reduce

#endif  // SAT3DM_REDUCE_LAYOUT_H_
