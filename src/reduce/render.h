#ifndef SAT3DM_SRC_REDUCE_RENDER_H_
#define SAT3DM_SRC_REDUCE_RENDER_H_

#include <cstddef>
#include <ostream>

#include "dm/instance.h"
#include "reduce/reduction.h"
#include "sat/formula.h"
#include "terminal/style.h"

namespace reduce {

/** Selects which groups of candidate triples to list. */
enum class Listing {
  /**
   * Lists truth-setting and clause triples up to the listing limit. It
   * describes how the garbage triples are formed.
   */
  kGadgets,
  /** Lists triples from all three groups up to the listing limit. */
  kAll,
  /** Omits the candidate triple listing. */
  kNone,
};

/**
 * Writes the clauses with variable and clause numbers starting at 1.
 * For example, with Unicode and no color, `examples/satisfiable.cnf` gives
 * the following formula. A bar marks the negation of a variable and `∨`
 * means that at least one of the literals must be true.
 *
 * ```text
 * 3SAT: 3 variables, 2 clauses
 *   c₁  u₁ ∨ ū₂ ∨ u₃
 *   c₂  ū₁ ∨ u₂ ∨ u₃
 * ```
 *
 * @param output The stream to write to.
 * @param formula The formula to write in clause order.
 * @param style Chooses the color and symbols for the output.
 */
void WriteFormula(
    std::ostream& output,
    const sat::Formula& formula,
    const terminal::Style& style
);

/**
 * Writes the element count per set and the triple counts for the instance.
 * In the output, `q` is the count in each of the three sets. The three
 * terms in `|M|` count truth-setting, clause, and garbage triples.
 *
 * For example, the counts for `examples/satisfiable.cnf` appear as follows
 * with Unicode and no color.
 *
 * ```text
 * 3DM: q = 2mn = 12, |M| = 2mn + 3m + 2m²n(n−1) = 12 + 6 + 48 = 66
 * ```
 *
 * @param output The stream to write to.
 * @param size The counts from Measure().
 * @param style Chooses the color and symbols for the output.
 */
void WriteSize(
    std::ostream& output,
    const Size& size,
    const terminal::Style& style
);

/**
 * Lists candidate triples in truth-setting, satisfaction-testing, and
 * garbage-collection order. One listing limit applies across all groups.
 * The headings count all triples in each group, and the listing counts
 * triples it omits under that limit. With Listing::kGadgets, the garbage
 * collection summary does not use any of the limit.
 *
 * For example, the first two rows for `examples/satisfiable.cnf` give the
 * true and false triples for variable 1. This excerpt uses Unicode without
 * color. When color is active, each of $`W`$, $`X`$, and $`Y`$ has its own
 * color for the elements in a triple.
 *
 * ```text
 * Truth setting (12 triples)
 *   u₁  T₁ᵗ  (ū₁[1], a₁[1], b₁[1])  (ū₁[2], a₁[2], b₁[2])
 *       T₁ᶠ  (u₁[1], a₁[2], b₁[1])  (u₁[2], a₁[1], b₁[2])
 * ```
 *
 * @param output The stream to write to.
 * @param reduction The reduction that supplies the triples and their names.
 * @param listing Which groups of triples to list or summarize.
 * @param limit The largest number of triple entries in this listing.
 * @param style Chooses the color and symbols for the output.
 */
void WriteTriples(
    std::ostream& output,
    const Reduction& reduction,
    Listing listing,
    std::size_t limit,
    const terminal::Style& style
);

/**
 * Summarizes a verified matching by its truth settings and the tips that
 * clause and garbage triples cover. A tip is an element that represents a
 * literal at one clause index.
 *
 * In the output, `leaves free` names tips still uncovered just after truth
 * setting. The next rows show which of those tips the clause and garbage
 * triples cover. Each displayed tip counts as one entry against the limit
 * because it stands for one selected triple at that stage. The heading
 * gives the full counts even when the limit is 0.
 *
 * For example, this is the matching summary for `examples/satisfiable.cnf`
 * with Unicode and no color.
 *
 * ```text
 * Matching: 12 triples cover each of the 36 elements exactly once
 *   u₁ = 1  T₁ᵗ  leaves free u₁[1] u₁[2]
 *   u₂ = 1  T₂ᵗ  leaves free u₂[1] u₂[2]
 *   u₃ = 1  T₃ᵗ  leaves free u₃[1] u₃[2]
 *   c₁  covers u₁[1]
 *   c₂  covers u₂[2]
 *   g₁, g₂  cover u₁[2] u₂[1] u₃[1] u₃[2]
 * ```
 *
 * @param output The stream to write to.
 * @param reduction The reduction whose instance the matching covers.
 * @param matching A matching that passed dm::Check() for that instance.
 * @param limit The largest number of entries in this matching summary.
 * @param style Chooses the color and symbols for the output.
 */
void WriteMatching(
    std::ostream& output,
    const Reduction& reduction,
    const dm::VerifiedMatching& matching,
    std::size_t limit,
    const terminal::Style& style
);

/**
 * Writes `satisfiable` and one value per variable from a model, an
 * assignment that makes every clause true. The values are `1` for true
 * and `0` for false, in variable order starting at 1.
 *
 * For example, the model from `examples/satisfiable.cnf` appears as follows
 * with Unicode and no color.
 *
 * ```text
 * satisfiable  u₁ = 1  u₂ = 1  u₃ = 1
 * ```
 *
 * @param output The stream to write to.
 * @param model The satisfying assignment to write.
 * @param style Chooses the color and symbols for the output.
 */
void WriteModel(
    std::ostream& output,
    const sat::Model& model,
    const terminal::Style& style
);

/**
 * Describes why dm::Check() rejected a candidate matching. Element names
 * use indices from 1, while raw triple IDs use indices from 0.
 *
 * @param reduction The reduction whose instance dm::Check() checked.
 * @param violation The matching violation from dm::Check().
 * @param style Chooses the color and symbols for element names.
 * @return A description such as `a₂[3] is in both triples 14 and 15`.
 */
[[nodiscard]] std::string FormatViolation(
    const Reduction& reduction,
    const dm::Violation& violation,
    const terminal::Style& style
);

}  // namespace reduce

#endif  // SAT3DM_SRC_REDUCE_RENDER_H_
