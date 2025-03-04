#include "cli/io.h"

#include <expected>
#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
#include <iterator>
#include <ostream>
#include <print>
#include <string>
#include <string_view>
#include <utility>

#include "diagnostics/diagnostic.h"
#include "diagnostics/render.h"
#include "diagnostics/source.h"
#include "terminal/capabilities.h"
#include "terminal/style.h"

namespace cli {

using terminal::Style;

void ReportError(std::string_view message) {
  const auto style = Style::For(terminal::OutputStream::kStderr);
  std::println(
      std::cerr,
      "{}: {}",
      style.Paint(terminal::Tone::kBad, "error"),
      message
  );
}

std::expected<diag::SourceFile, std::string> ReadSource(
    const std::filesystem::path& path
) {
  std::ifstream file(path, std::ios::binary);
  if (!file)
    return std::unexpected(
        std::format("cannot open '{}' for reading", path.string())
    );
  std::string text{
      std::istreambuf_iterator<char>(file),
      std::istreambuf_iterator<char>()
  };
  return diag::SourceFile::From(path.string(), std::move(text));
}

void ReportDiagnostics(
    const diag::SourceFile& source,
    const diag::DiagnosticSet& diagnostics,
    bool verbose
) {
  if (diagnostics.items.empty()) return;
  diag::Render(std::cerr, source, diagnostics, {.verbose = verbose});
}

Output::Output(std::ofstream file, terminal::Style style)
    : file_(std::move(file)), style_(style) {}

std::expected<Output, std::string> Output::Open(
    const std::filesystem::path& path
) {
  if (path.empty()) {
    return Output({}, Style::For(terminal::OutputStream::kStdout));
  }
  std::ofstream file(path);
  if (!file) {
    return std::unexpected(
        std::format("cannot open '{}' for writing", path.string())
    );
  }
  return Output(std::move(file), Style::Plain());
}

std::ostream& Output::Stream() {
  if (file_.is_open()) return file_;
  return std::cout;
}

}  // namespace cli
