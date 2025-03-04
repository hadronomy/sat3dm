#ifndef SAT3DM_SRC_CLI_HELP_H_
#define SAT3DM_SRC_CLI_HELP_H_

#include <memory>

#include <CLI/FormatterFwd.hpp>

namespace cli {

/**
 * Creates the formatter for the command help pages.
 * The `EXAMPLES` section uses one example per line of the CLI11 footer
 * property. AddCommand() uses that property to supply its example lines.
 *
 * @return A formatter for `CLI::App::formatter`.
 */
[[nodiscard]] std::shared_ptr<CLI::FormatterBase> MakeHelpFormatter();

}  // namespace cli

#endif  // SAT3DM_SRC_CLI_HELP_H_
