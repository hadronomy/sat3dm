#ifndef SAT3DM_DIAGNOSTICS_RENDER_H_
#define SAT3DM_DIAGNOSTICS_RENDER_H_

#include <ostream>

#include "diagnostics/diagnostic.h"
#include "diagnostics/source.h"

namespace diag {

/** When the renderer uses color. */
enum class ColorMode { kAuto, kAlways, kNever };

/** The character set for source excerpts. */
enum class CharSet { kAuto, kUnicode, kAscii };

/** How Render() writes the diagnostics. */
struct RenderOptions {
  /**
   * With ColorMode::kAuto, the renderer follows the color setting for standard
   * error.
   */
  ColorMode color = ColorMode::kAuto;
  /**
   * With CharSet::kAuto, the renderer uses the locale to select Unicode or
   * ASCII.
   */
  CharSet charset = CharSet::kAuto;
  /**
   * If true, the renderer writes each distinct diagnostic in full. If false,
   * it can group diagnostics with the same code into a list of locations.
   */
  bool verbose = false;
};

/**
 * Writes diagnostics with the source lines that cause them, in the style of
 * rustc.
 *
 * @code{.unparsed}
 * █ error[E0008]: unknown variable
 *   --> examples/errors.cnf:5:6
 *   4 │ 1 2 0
 *     │
 *   5 │ 1 -2 5 0
 *     │      ∿
 *     │      ↑ the problem line declares only 3 variables
 *   6 │ 2 -3 2 0
 * @endcode
 *
 * The renderer groups diagnostics by code in order of first appearance. If
 * a diagnostic has labels, the renderer includes it only if at least one
 * label has a new combination of code, span, and message.
 *
 * @param output The stream to write to, normally standard error.
 * @param source The file that the diagnostics refer to.
 * @param diagnostics The errors to write.
 * @param options When to use color and which character set to use. Also
 *     controls whether to show each diagnostic in full.
 */
void Render(
    std::ostream& output,
    const SourceFile& source,
    const DiagnosticSet& diagnostics,
    const RenderOptions& options = {}
);

}  // namespace diag

#endif  // SAT3DM_DIAGNOSTICS_RENDER_H_
