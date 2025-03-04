#ifndef SAT3DM_SRC_CLI_IO_H_
#define SAT3DM_SRC_CLI_IO_H_

#include <expected>
#include <filesystem>
#include <fstream>
#include <ostream>
#include <string>
#include <string_view>

#include "diagnostics/diagnostic.h"
#include "diagnostics/source.h"
#include "terminal/style.h"

namespace cli {

/**
 * Writes one error message to standard error. It uses `error:` as the
 * prefix and applies terminal::Style::For() to choose whether `error`
 * appears in red.
 *
 * @param message The text to write after the prefix.
 */
void ReportError(std::string_view message);

/**
 * Reads a source file in binary mode and records its display name and
 * line starts so diagnostics can locate errors in the text.
 *
 * @param path The path to open for reading. Its string is the display name.
 * @return The source file, or an error message if the file fails to open.
 */
[[nodiscard]] std::expected<diag::SourceFile, std::string> ReadSource(
    const std::filesystem::path& path
);

/**
 * Writes input diagnostics to standard error. It writes nothing if the
 * diagnostic set is empty.
 *
 * @param source The source file whose text contains the marked spans.
 * @param diagnostics The diagnostic set from parsing that source.
 * @param verbose Passes the verbosity setting to diag::Render(), which
 *     defines when diagnostics are duplicates and when it groups them.
 */
void ReportDiagnostics(
    const diag::SourceFile& source,
    const diag::DiagnosticSet& diagnostics,
    bool verbose
);

/**
 * Holds the stream and formatting style for a command's result.
 * Files opened through this type use Unicode without color. Standard
 * output uses the terminal and locale policy of terminal::Style::For().
 */
class Output {
 public:
  /**
   * Opens a file for the command's result or selects standard output.
   * If the file exists, opening it truncates its contents.
   *
   * @param path The file to open for writing, or an empty path for
   *     standard output.
   * @return The output stream with its style, or an error message if
   *     the file fails to open.
   */
  [[nodiscard]] static std::expected<Output, std::string> Open(
      const std::filesystem::path& path
  );

  /**
   * @return Standard output or a reference to the file stream owned by
   *     this object.
   */
  [[nodiscard]] std::ostream& Stream();

  /**
   * @return This object's style. Files use Unicode without color, while
   *     standard output uses terminal::Style::For().
   */
  // NOLINTNEXTLINE(readability-identifier-naming): Google style accessor.
  [[nodiscard]] const terminal::Style& style() const { return style_; }

 private:
  Output(std::ofstream file, terminal::Style style);

  std::ofstream file_;
  terminal::Style style_;
};

}  // namespace cli

#endif  // SAT3DM_SRC_CLI_IO_H_
