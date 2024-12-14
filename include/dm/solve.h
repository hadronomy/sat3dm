#ifndef SAT3DM_DM_SOLVE_H_
#define SAT3DM_DM_SOLVE_H_

#include <cstdint>
#include <variant>

#include "dm/instance.h"

namespace dm {

/** A matching of the instance that Solve() searches. */
struct Found {
  /** The $`q`$ triple IDs. */
  Matching matching;
};

/** The search exhausted the viable choices without finding a matching. */
struct NoMatching {};

/** The search needs more choices than its limit permits. */
struct LimitReached {
  /** The number of choices that the search made. */
  std::uint64_t limit;
};

/** The three ways in which a search can end. */
using SolveResult = std::variant<Found, NoMatching, LimitReached>;

/**
 * Finds a matching with Algorithm X and dancing links.
 *
 * The solver treats 3DM as an exact cover problem. It uses the $`3q`$
 * elements as items and the triples as options. See Knuth, *The Art of Computer
 * Programming*, Volume 4B, Section 7.2.2.1.
 *
 * At each step, the search covers the element with the fewest triples left.
 * Each triple that the search puts in the partial matching counts as one
 * choice. The search uses $`O(q + |M|)`$ memory.
 *
 * @param instance The instance to solve.
 * @param max_choices The maximum number of choices that the search can try.
 * @return Found if the solver finds a matching. NoMatching if it exhausts
 *     the search. LimitReached if it needs another choice at the limit.
 */
[[nodiscard]] SolveResult Solve(
    const Instance& instance,
    std::uint64_t max_choices
);

}  // namespace dm

#endif  // SAT3DM_DM_SOLVE_H_
