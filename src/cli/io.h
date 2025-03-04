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
 * Writes `error: <message>` to standard error, with `error` in red if standard
 * error shows color.
 *
 * @param message The error message to write after the prefix.
 */
void ReportError(std::string_view message);

/**
 * Reads all of an input file.
 *
 * @param path The file to read.
 * @return The contents of the file, or an error if the file does not open.
 */
[[nodiscard]] std::expected<diag::SourceFile, std::string> ReadSource(
    const std::filesystem::path& path
);

/**
 * Writes diagnostics to standard error if the set is nonempty.
 *
 * @param source The file that the diagnostics refer to.
 * @param diagnostics The errors to write.
 * @param verbose If true, writes each distinct diagnostic in full. If false,
 *     groups diagnostics with the same code when possible.
 */
void ReportDiagnostics(
    const diag::SourceFile& source,
    const diag::DiagnosticSet& diagnostics,
    bool verbose
);

/**
 * The destination for the result of a command.
 *
 * Files use Unicode without color. Standard output follows the terminal
 * and locale settings.
 */
class Output {
 public:
  /**
   * Opens the destination.
   *
   * @param path The file to write, or an empty path for standard output.
   * @return The destination, or an error if the file does not open.
   */
  [[nodiscard]] static std::expected<Output, std::string> Open(
      const std::filesystem::path& path
  );

  /** @return The stream to write to. */
  [[nodiscard]] std::ostream& Stream();

  /** @return The style that suits the destination. */
  // NOLINTNEXTLINE(readability-identifier-naming): Google style accessor.
  [[nodiscard]] const terminal::Style& style() const { return style_; }

 private:
  Output(std::ofstream file, terminal::Style style);

  std::ofstream file_;
  terminal::Style style_;
};

}  // namespace cli

#endif  // SAT3DM_SRC_CLI_IO_H_
