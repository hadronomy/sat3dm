#include <cctype>
#include <format>
#include <memory>
#include <print>
#include <string>

#include <CLI/CLI.hpp>

#include "cli/commands.h"
#include "cli/io.h"
#include "diagnostics/diagnostic.h"
#include "terminal/capabilities.h"
#include "terminal/style.h"

namespace cli {

namespace {

int RunExplain(std::string code) {
  for (auto& character : code) {
    character =
        static_cast<char>(std::toupper(static_cast<unsigned char>(character)));
  }
  const auto entry = diag::Explain(code);
  if (!entry) {
    ReportError(std::format("unknown diagnostic code '{}'", code));
    return 1;
  }
  const auto style = terminal::Style::For(terminal::OutputStream::kStdout);
  std::println(
      "{} {}",
      style.Paint(terminal::Tone::kStrong, entry->code),
      entry->title
  );
  std::println("  {}", entry->hint);
  return 0;
}

}  // namespace

void RegisterExplain(CLI::App& app, int& exit_code) {
  auto& command = AddCommand(
      app,
      "explain",
      "Explain a diagnostic code and how to correct the error",
      {"sat3dm explain E0005"}
  );
  auto code = std::make_shared<std::string>();
  command.add_option("code", *code, "Diagnostic code, such as E0005")
      ->required();
  command.callback([code, &exit_code] { exit_code = RunExplain(*code); });
}

}  // namespace cli
