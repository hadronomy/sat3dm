#include <format>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include <CLI/CLI.hpp>

#include "cli/commands.h"
#include "cli/help.h"
#include "terminal/capabilities.h"
#include "terminal/style.h"

namespace cli {

namespace {

std::string Join(const std::vector<std::string>& lines) {
  std::string text;
  for (const auto& line : lines) {
    if (!text.empty()) text += '\n';
    text += line;
  }
  return text;
}

/** Directs the reader to the help page for the command that failed. */
std::string FailureMessage(const CLI::App* app, const CLI::Error& error) {
  const auto style = terminal::Style::For(terminal::OutputStream::kStderr);
  std::string path = app->get_name();
  for (auto used = app->get_subcommands(); !used.empty();
       used = used.front()->get_subcommands()) {
    path += " " + used.front()->get_name();
  }
  return std::format(
      "{}: {}\n{}\n",
      style.Paint(terminal::Tone::kBad, "error"),
      error.what(),
      style.Paint(
          terminal::Tone::kMuted,
          std::format("Run '{} -help' for help with this command.", path)
      )
  );
}

}  // namespace

CLI::App& AddCommand(
    CLI::App& app,
    std::string name,
    std::string description,
    std::vector<std::string> examples
) {
  auto& command = *app.add_subcommand(std::move(name), std::move(description));
  command.allow_non_standard_option_names();
  command.set_help_flag("-help,--help", "Show this help page");
  command.footer(Join(examples));
  return command;
}

int Main(int argc, char** argv) {
  CLI::App app(
      "Reduce 3SAT to three-dimensional matching (3DM). Run reduce -solve "
      "to search for a matching.",
      "sat3dm"
  );
  app.allow_non_standard_option_names();
  app.set_help_flag();
  app.formatter(MakeHelpFormatter());
  app.failure_message(FailureMessage);
  app.require_subcommand(1);
  int exit_code = 0;
  RegisterReduce(app, exit_code);
  RegisterExplain(app, exit_code);
  app.set_help_flag("-help,--help", "Show this help page");
  app.footer(Join({
      "sat3dm reduce -in examples/satisfiable.cnf",
      "sat3dm reduce -in examples/satisfiable.cnf -solve",
      "sat3dm explain E0005",
  }));
  if (argc == 1) {
    std::cout << app.help();
    return 0;
  }
  try {
    app.parse(argc, argv);
  } catch (const CLI::ParseError& error) {
    return app.exit(error) == 0 ? 0 : 1;
  }
  return exit_code;
}

}  // namespace cli
