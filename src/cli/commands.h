#ifndef SAT3DM_SRC_CLI_COMMANDS_H_
#define SAT3DM_SRC_CLI_COMMANDS_H_

#include <format>
#include <string>
#include <utility>
#include <vector>

#include <CLI/App.hpp>
#include <CLI/Validators.hpp>

namespace cli {

/**
 * Adds a subcommand whose long options start with one dash, such as `-in`.
 *
 * Add the options to the returned subcommand.
 *
 * @param app The application to which this function adds the subcommand.
 * @param name The word that selects the subcommand.
 * @param description One sentence for the help page.
 * @param examples The commands to show under EXAMPLES. Use one string per
 *     command line.
 * @return The new subcommand.
 */
CLI::App& AddCommand(
    CLI::App& app,
    std::string name,
    std::string description,
    std::vector<std::string> examples
);

/**
 * Joins the accepted words for an option.
 *
 * @code{.cpp}
 * Words<int>({{"gadgets", 0}, {"all", 1}});  // "gadgets|all"
 * @endcode
 *
 * @tparam T The type of the values.
 * @param choices Each word with its value.
 * @return The words, with `|` between them.
 */
template <typename T>
[[nodiscard]] std::string Words(
    const std::vector<std::pair<std::string, T>>& choices
) {
  std::string words;
  for (const auto& [word, value] : choices) {
    words += (words.empty() ? "" : "|") + word;
  }
  return words;
}

/**
 * Makes a validator that converts a word to its value.
 *
 * CLI11 stores the value in the option. The validator lists the accepted
 * words if the input does not match any of them.
 *
 * @tparam T An enumeration or integer type.
 * @param choices Each accepted word with its value.
 * @return The validator, for `CLI::Option::transform`.
 */
template <typename T>
[[nodiscard]] CLI::Validator OneOf(
    std::vector<std::pair<std::string, T>> choices
) {
  return CLI::Validator(
      [choices, words = Words(choices)](std::string& text) -> std::string {
        for (const auto& [word, value] : choices) {
          if (text != word) continue;
          text = std::to_string(static_cast<long long>(value));
          return {};
        }
        return std::format("expected one of {}. Received '{}'", words, text);
      },
      ""
  );
}

/**
 * Adds the `reduce` command, which reduces a 3SAT formula to 3DM.
 *
 * @param app The application to which this function adds the command.
 * @param exit_code Receives the exit status when the command runs.
 */
void RegisterReduce(CLI::App& app, int& exit_code);

/**
 * Adds the `explain` command, which describes a diagnostic code.
 *
 * @param app The application to which this function adds the command.
 * @param exit_code Receives the exit status when the command runs.
 */
void RegisterExplain(CLI::App& app, int& exit_code);

/**
 * Runs the program.
 *
 * Without arguments, the program writes its help page.
 *
 * @param argc The number of arguments, including the program name.
 * @param argv The arguments.
 * @return 0 on success or 1 on error.
 */
[[nodiscard]] int Main(int argc, char** argv);

}  // namespace cli

#endif  // SAT3DM_SRC_CLI_COMMANDS_H_
