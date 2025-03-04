#ifndef SAT3DM_SRC_CLI_COMMANDS_H_
#define SAT3DM_SRC_CLI_COMMANDS_H_

#include <format>
#include <string>
#include <utility>
#include <vector>

#include <CLI/App.hpp>
#include <CLI/Validators.hpp>

/** Registers commands and reports the result of a command to the shell. */
namespace cli {

/**
 * Adds a subcommand that accepts single-dash long options such as `-in`.
 * It registers `-help` and `--help`. Add the command's other options to
 * the returned object.
 *
 * @param app The application that will own the subcommand.
 * @param name The word that selects the subcommand.
 * @param description One sentence for the help page.
 * @param examples One example per line. The helper stores the lines in
 *     the CLI11 footer for the help formatter's `EXAMPLES` section.
 * @return A reference to the new subcommand owned by @p app.
 */
CLI::App& AddCommand(
    CLI::App& app,
    std::string name,
    std::string description,
    std::vector<std::string> examples
);

/**
 * Joins the names of accepted option values in the order supplied.
 * For example, `Words<int>({{"gadgets", 0}, {"all", 1}})` returns
 * `gadgets|all`.
 *
 * @tparam T The type of the option values.
 * @param choices Each accepted name with its value.
 * @return The names separated by `|`, or an empty string for no choices.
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
 * Creates a CLI11 validator that matches the input to an accepted name.
 * If the input matches exactly, the validator replaces it with the
 * value's decimal string for CLI11 to parse. For example, if `all` maps
 * to `1`, the validator replaces `all` with the string `"1"`.
 * If no name matches, it leaves the input intact and returns an error
 * that lists the accepted names.
 *
 * @tparam T An enumeration or integer type.
 * @param choices Each accepted name with its value. The validator uses
 *     the first match and converts its value through `long long`.
 * @return A validator for `CLI::Option::transform`.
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
 * Registers `reduce`, which builds a three-dimensional matching (3DM)
 * instance from a 3SAT formula. With `-solve`, it searches for triples
 * that together cover every element once.
 *
 * @param app The application that will own the command.
 * @param exit_code The variable that receives the exit status. The
 *     command's callback holds a reference to it, so it must remain
 *     alive while the callback can run.
 */
void RegisterReduce(CLI::App& app, int& exit_code);

/**
 * Registers `explain`, which prints the meaning and repair hint for an
 * input error code such as `E0005`.
 *
 * @param app The application that will own the command.
 * @param exit_code The variable that receives the exit status. The
 *     command's callback holds a reference to it, so it must remain
 *     alive while the callback can run.
 */
void RegisterExplain(CLI::App& app, int& exit_code);

/**
 * Runs the command named in the arguments. If the caller supplies only
 * the program name, it writes the main help page.
 *
 * @param argc The number of arguments, including the program name.
 * @param argv The argument list supplied to main().
 * @return Exit status 0 for success, including help and a completed
 *     search that finds no matching. Returns 1 on error, including a
 *     search that reaches its limit before it can give a verdict.
 */
[[nodiscard]] int Main(int argc, char** argv);

}  // namespace cli

#endif  // SAT3DM_SRC_CLI_COMMANDS_H_
