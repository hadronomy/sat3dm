#ifndef SAT3DM_DM_SOLVE_H_
#define SAT3DM_DM_SOLVE_H_

#include <cstdint>
#include <variant>

#include "dm/instance.h"

namespace dm {

/** A matching that Solve() found for the given instance. */
struct Found {
  /** The selected triple IDs in search order, stored as a plain list. */
  Matching matching;
};

/** The search exhausted the viable choices and ruled out a matching. */
struct NoMatching {};

/** The search used its budget and needs another choice to continue. */
struct LimitReached {
  /** The supplied choice budget, which the search used in full. */
  std::uint64_t limit;
};

/**
 * The instance needs more search nodes than 32-bit node indices can name,
 * so the search does not start.
 */
struct TooLarge {
  /** The number of search nodes the instance needs, $`1 + 3(q + t)`$. */
  std::uint64_t nodes;
};

/** The four ways in which a search can end. */
using SolveResult = std::variant<Found, NoMatching, LimitReached, TooLarge>;

/**
 * Searches for a selection of triples that covers every element exactly once.
 *
 * Each attempt to add a triple counts as one choice, even if the search
 * later removes that triple. The search can finish with the budget fully
 * used if it reaches a result before it needs another choice.
 *
 * The search treats each element as an item to cover. Algorithm X picks the
 * uncovered element that belongs to the fewest triples still available.
 * Dancing links remove triples that conflict with a choice and restore them
 * when the search backtracks to try another choice. See Knuth, *The Art of
 * Computer Programming*, Volume 4B, Section 7.2.2.1.
 *
 * The search uses $`O(q + t)`$ memory, where $`q`$ is the size of one element
 * set and $`t`$ is the number of triples in the instance. It needs
 * $`1 + 3(q + t)`$ nodes: a root, one header per element, and three nodes per
 * triple. The node indices are 32-bit, so the count can be at most
 * $`2^{32} - 1`$. A larger instance gets TooLarge before the search
 * allocates any memory.
 *
 * @param instance A 3DM instance with valid element indices.
 * @param max_choices The largest number of choices the search can try.
 * @return Found with the selected triple IDs if the search finds a matching.
 *     NoMatching if it exhausts the search. LimitReached if it needs another
 *     choice after it uses the full budget. TooLarge if the node count
 *     exceeds $`2^{32} - 1`$.
 */
[[nodiscard]] SolveResult Solve(
    const Instance& instance,
    std::uint64_t max_choices
);

}  // namespace dm

#endif  // SAT3DM_DM_SOLVE_H_
