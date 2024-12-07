#ifndef SAT3DM_SAT_DIMACS_H_
#define SAT3DM_SAT_DIMACS_H_

#include <expected>

#include "diagnostics/diagnostic.h"
#include "diagnostics/source.h"
#include "sat/formula.h"

namespace sat {

/**
 * Reads a 3SAT formula from DIMACS CNF, a text format for lists of clauses.
 *
 * The problem line `p cnf <variables> <clauses>` gives both counts and must
 * appear once, before the clauses. In this example, `p cnf 3 2` declares
 * three variables and two clauses.
 *
 * ```text
 * c two clauses
 * p cnf 3 2
 * 1 -2 3 0
 * -1 2 3 0
 * ```
 *
 * In the first clause, `1` and `3` name variables 1 and 3. The minus sign
 * on `-2` names the negation of variable 2. DIMACS variable numbers start
 * at 1, so the parser subtracts one to get each C++ variable index.
 *
 * Each `0` ends a clause, so clauses can span lines or share one line. The
 * parser skips a line if its first word starts with `c` and stops reading
 * if the first word is exactly `%`.
 *
 * The variable count must be at most 2,147,483,647, and the clause count
 * must match the number of clauses that end in `0`. Each clause must have
 * exactly three distinct literals. A variable and its negation count as
 * distinct literals.
 *
 * @param source The original text, its display name, and its line starts.
 * @return The formula on success or the collected diagnostics on failure.
 *     Each label refers to a byte span in @p source. The parser reports
 *     syntax and count errors before it checks variable bounds and repeats.
 *     It checks those two rules only with a valid problem line. Each clause
 *     it checks ends in `0` and has three nonzero integers within the
 *     parser's accepted range of $`-2{,}147{,}483{,}647`$ to
 *     $`2{,}147{,}483{,}647`$.
 */
[[nodiscard]] std::expected<Formula, diag::DiagnosticSet> ParseDimacs(
    const diag::SourceFile& source
);

}  // namespace sat

#endif  // SAT3DM_SAT_DIMACS_H_
