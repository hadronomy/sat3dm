#ifndef SAT3DM_SRC_CLI_HELP_H_
#define SAT3DM_SRC_CLI_HELP_H_

#include <memory>

#include <CLI/FormatterFwd.hpp>

namespace cli {

/**
 * Makes a formatter for the command help pages.
 *
 * The formatter uses the footer of the command as the list of examples.
 * Each line of the footer is one example.
 *
 * @return A formatter for `CLI::App::formatter`.
 */
[[nodiscard]] std::shared_ptr<CLI::FormatterBase> MakeHelpFormatter();

}  // namespace cli

#endif  // SAT3DM_SRC_CLI_HELP_H_
