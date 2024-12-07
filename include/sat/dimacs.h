#ifndef SAT3DM_SAT_DIMACS_H_
#define SAT3DM_SAT_DIMACS_H_

#include <expected>

#include "diagnostics/diagnostic.h"
#include "diagnostics/source.h"
#include "sat/formula.h"

namespace sat {

/**
 * Reads a 3SAT formula in DIMACS CNF.
 *
 * - The parser treats a line as a comment if its first word starts with `c`.
 * - The problem line `p cnf <variables> <clauses>` comes before the clauses.
 * - Each clause is a list of nonzero integers that ends with `0`. For a
 * positive integer k, `k` denotes u_k and `-k` denotes its negation.
 * - A clause can continue on the next line.
 * - A line whose first word is `%` ends the formula.
 *
 * @code{.unparsed}
 * c (u1 or not u2 or u3) and (not u1 or u2 or u3)
 * p cnf 3 2
 * 1 -2 3 0
 * -1 2 3 0
 * @endcode
 *
 * Each clause must contain exactly three distinct literals. The parser checks
 * for unknown variables and repeated literals only in complete clauses with
 * three valid integer tokens and a valid problem line.
 *
 * @param source The text of the file.
 * @return The formula or the diagnostics. Syntax diagnostics precede the
 *     checks for unknown variables and repeated literals. Each label refers
 *     to a byte span in @p source.
 */
[[nodiscard]] std::expected<Formula, diag::DiagnosticSet> ParseDimacs(
    const diag::SourceFile& source
);

}  // namespace sat

#endif  // SAT3DM_SAT_DIMACS_H_
