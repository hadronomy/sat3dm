#ifndef SAT3DM_SRC_REDUCE_RENDER_H_
#define SAT3DM_SRC_REDUCE_RENDER_H_

#include <cstddef>
#include <ostream>

#include "dm/instance.h"
#include "reduce/reduction.h"
#include "sat/formula.h"
#include "terminal/style.h"

namespace reduce {

/** The triples of $`M`$ to list. */
enum class Listing {
  /** The triples of $`T`$ and $`C`$, with a summary of $`G`$. */
  kGadgets,
  /** The triples of T, C, and G. */
  kAll,
  /** No triples. */
  kNone,
};

/**
 * Writes the clauses of a formula in the notation of Garey and Johnson, with
 * indices from 1.
 *
 * @code{.unparsed}
 * 3SAT: 3 variables, 2 clauses
 *   c₁  u₁ ∨ ū₂ ∨ u₃
 *   c₂  ū₁ ∨ u₂ ∨ u₃
 * @endcode
 *
 * @param output The stream to write to.
 * @param formula The formula to write.
 * @param style The color and symbols of @p output.
 */
void WriteFormula(
    std::ostream& output,
    const sat::Formula& formula,
    const terminal::Style& style
);

/**
 * Writes the counts of elements and triples with their formulas.
 *
 * @code{.unparsed}
 * 3DM: q = 2mn = 12, |M| = 2mn + 3m + 2m²n(n−1) = 12 + 6 + 48 = 66
 * @endcode
 *
 * @param output The stream to write to.
 * @param size The sizes, from Measure().
 * @param style The color and symbols of @p output.
 */
void WriteSize(
    std::ostream& output,
    const Size& size,
    const terminal::Style& style
);

/**
 * Lists triples in groups by gadget.
 *
 * If the style uses color, $`W`$, $`X`$, and $`Y`$ each have a
 * different color. The listing shows at most @p limit triples and counts any
 * triples it omits.
 *
 * @code{.unparsed}
 * Truth setting (12 triples)
 *   u₁  T₁ᵗ  (ū₁[1], a₁[1], b₁[1])  (ū₁[2], a₁[2], b₁[2])
 *       T₁ᶠ  (u₁[1], a₁[2], b₁[1])  (u₁[2], a₁[1], b₁[2])
 * @endcode
 *
 * @param output The stream to write to.
 * @param reduction The reduction whose triples to write.
 * @param listing Which triples to write.
 * @param limit The largest number of triples to write.
 * @param style The color and symbols of @p output.
 */
void WriteTriples(
    std::ostream& output,
    const Reduction& reduction,
    Listing listing,
    std::size_t limit,
    const terminal::Style& style
);

/**
 * Shows the role of each triple in a matching.
 *
 * Each ring sets a truth value and leaves tips free. Each clause triple
 * covers one tip. The garbage triples cover the remaining free tips. The
 * listing shows at most @p limit triples.
 *
 * @code{.unparsed}
 * Matching: 12 triples cover each of the 36 elements exactly once
 *   u₁ = 1  T₁ᵗ  leaves free u₁[1] u₁[2]
 *   u₂ = 1  T₂ᵗ  leaves free u₂[1] u₂[2]
 *   u₃ = 1  T₃ᵗ  leaves free u₃[1] u₃[2]
 *   c₁  covers u₁[1]
 *   c₂  covers u₂[2]
 *   g₁, g₂  cover u₁[2] u₂[1] u₃[1] u₃[2]
 * @endcode
 *
 * @param output The stream to write to.
 * @param reduction The reduction that supplies the instance for @p matching.
 * @param matching The matching to explain.
 * @param limit The largest number of triples to write.
 * @param style The color and symbols of @p output.
 */
void WriteMatching(
    std::ostream& output,
    const Reduction& reduction,
    const dm::VerifiedMatching& matching,
    std::size_t limit,
    const terminal::Style& style
);

/**
 * Writes the values in a satisfying assignment.
 *
 * @code{.unparsed}
 * satisfiable  u₁ = 1  u₂ = 1  u₃ = 1
 * @endcode
 *
 * @param output The stream to write to.
 * @param model The satisfying assignment.
 * @param style The color and symbols of @p output.
 */
void WriteModel(
    std::ostream& output,
    const sat::Model& model,
    const terminal::Style& style
);

/**
 * Describes why a list of triples fails the check.
 *
 * @param reduction The reduction that names the elements.
 * @param violation The violation that dm::Check() found.
 * @param style The color and symbols of the text.
 * @return A sentence such as `a₂[3] is in both triples 14 and 15`.
 */
[[nodiscard]] std::string FormatViolation(
    const Reduction& reduction,
    const dm::Violation& violation,
    const terminal::Style& style
);

}  // namespace reduce

#endif  // SAT3DM_SRC_REDUCE_RENDER_H_
