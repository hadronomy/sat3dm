#ifndef SAT3DM_DIAGNOSTICS_RENDER_H_
#define SAT3DM_DIAGNOSTICS_RENDER_H_

#include <ostream>

#include "diagnostics/diagnostic.h"
#include "diagnostics/source.h"

namespace diag {

/** When the renderer uses color. */
enum class ColorMode { kAuto, kAlways, kNever };

/** The character set for the marks and borders around source text. */
enum class CharSet { kAuto, kUnicode, kAscii };

/** How Render() writes the diagnostics. */
struct RenderOptions {
  /**
   * ColorMode::kAuto uses the color setting for standard error, even if
   * Render() writes to a different stream.
   */
  ColorMode color = ColorMode::kAuto;
  /**
   * CharSet::kAuto selects Unicode or ASCII from the locale for every
   * output stream.
   */
  CharSet charset = CharSet::kAuto;
  /**
   * If true, writes every diagnostic that survives Render()'s duplicate
   * check in full. If false, a group can use one heading and a list of
   * locations when it has multiple reports and the first has a label.
   */
  bool verbose = false;
};

/**
 * Writes input error reports and shows where their source labels point.
 *
 * In this report, `E0008` identifies an unknown variable. The location
 * gives line 5, byte column 6. The label marks `5` in the clause and
 * explains why that variable number is out of range.
 *
 * ```text
 * █ error[E0008]: unknown variable
 *   --> examples/errors.cnf:5:6
 *   4 │ 1 2 0
 *     │
 *   5 │ 1 -2 5 0
 *     │      ∿
 *     │      ↑ the problem line declares only 3 variables
 *   6 │ 2 -3 2 0
 * ```
 *
 * The renderer keeps every report without labels. It keeps a labeled report
 * if it adds at least one new combination of diagnostic code, source span,
 * and label message.
 *
 * It then groups the remaining reports by code, in order of first appearance.
 * A group with multiple reports uses one heading and up to three locations
 * if the first report has a label. In verbose mode, the renderer writes
 * each remaining report in full.
 *
 * @param output The stream to write to, normally standard error.
 * @param source The file whose text and line starts the labels refer to.
 * @param diagnostics The diagnostic set in collection order.
 * @param options The display options for this call.
 * @pre Every label span is a valid byte range in @p source. If a group
 *     uses a list of locations, each of its first three reports (or all
 *     reports if fewer) must have a label.
 */
void Render(
    std::ostream& output,
    const SourceFile& source,
    const DiagnosticSet& diagnostics,
    const RenderOptions& options = {}
);

}  // namespace diag

#endif  // SAT3DM_DIAGNOSTICS_RENDER_H_
