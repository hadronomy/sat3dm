#ifndef SAT3DM_TESTS_SUPPORT_CLI_H_
#define SAT3DM_TESTS_SUPPORT_CLI_H_

#include <expected>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace test_support {

struct ProcessOutput {
  int exit_code;
  std::string standard_output;
  std::string error_output;
};

/**
 * Runs the program from the repository root with plain output and a
 * two-minute time limit.
 *
 * @param arguments The arguments after the program name.
 * @param input The text for standard input. If the text is empty, the helper
 *     closes standard input at once.
 * @return The exit status and output, or an error from the process runner.
 */
std::expected<ProcessOutput, std::error_code> RunCli(
    std::vector<std::string> arguments,
    std::string_view input = {}
);

}  // namespace test_support

#endif  // SAT3DM_TESTS_SUPPORT_CLI_H_
