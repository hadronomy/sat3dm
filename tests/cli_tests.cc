#include <cstddef>
#include <filesystem>
#include <format>
#include <string>
#include <string_view>
#include <vector>

#include <catch2/catch_message.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include "support/cli.h"
#include "support/files.h"

namespace {

struct OutputFixture {
  std::string_view name;
  std::vector<std::string> arguments;
};

std::string Transcript(const test_support::ProcessOutput& output) {
  return std::format(
      "exit={}\n{}{}",
      output.exit_code,
      output.standard_output,
      output.error_output
  );
}

TEST_CASE("CLI output and exit status match the fixtures", "[cli][output]") {
  const auto fixture = GENERATE(
      OutputFixture{"help", {"-help"}},
      OutputFixture{"reduce_help", {"reduce", "-help"}},
      OutputFixture{
          "reduce_gadgets",
          {"reduce", "-in", "examples/satisfiable.cnf"}
      },
      OutputFixture{
          "reduce_solve",
          {"reduce",
           "-in",
           "examples/satisfiable.cnf",
           "-solve",
           "-show",
           "none"}
      },
      OutputFixture{
          "reduce_all",
          {"reduce",
           "-in",
           "examples/satisfiable.cnf",
           "-show",
           "all",
           "-limit",
           "30"}
      },
      OutputFixture{
          "reduce_unsatisfiable",
          {"reduce",
           "-in",
           "examples/unsatisfiable.cnf",
           "-solve",
           "-show",
           "none"}
      },
      OutputFixture{
          "reduce_too_large",
          {"reduce", "-in", "examples/unsatisfiable.cnf", "-max-triples", "100"}
      },
      OutputFixture{
          "reduce_choice_limit",
          {"reduce",
           "-in",
           "examples/unsatisfiable.cnf",
           "-solve",
           "-show",
           "none",
           "-max-choices",
           "5"}
      },
      OutputFixture{
          "reduce_diagnostics",
          {"reduce", "-in", "examples/errors.cnf"}
      },
      OutputFixture{"explain", {"explain", "E0005"}},
      OutputFixture{"explain_unknown", {"explain", "BOGUS"}}
  );
  CAPTURE(fixture.name);
  const auto result = test_support::RunCli(fixture.arguments);
  REQUIRE(result.has_value());
  const auto expected = test_support::ReadFile(
      test_support::SourceRoot() / "tests/expected" /
      std::format("{}.txt", fixture.name)
  );
  CHECK(Transcript(*result) == expected);
}

TEST_CASE("The CLI writes plain text to the -out file", "[cli][io]") {
  test_support::TemporaryDirectory directory;
  const auto path = directory.Path() / "reduction.txt";
  const auto result = test_support::RunCli(
      {"reduce",
       "-in",
       "examples/satisfiable.cnf",
       "-solve",
       "-out",
       path.string()}
  );
  REQUIRE(result.has_value());
  CHECK(result->exit_code == 0);
  CHECK(result->standard_output.empty());
  const auto written = test_support::ReadFile(path);
  CHECK(written.contains("3DM"));
  CHECK_FALSE(written.contains('\x1b'));
}

TEST_CASE(
    "The CLI rejects invalid examples and solves valid examples",
    "[cli][corpus]"
) {
  std::size_t example_count = 0;
  for (const auto& entry : std::filesystem::recursive_directory_iterator(
           test_support::SourceRoot() / "examples"
       )) {
    if (entry.path().extension() != ".cnf") continue;
    CAPTURE(entry.path());
    ++example_count;
    const auto result = test_support::RunCli(
        {"reduce", "-in", entry.path().string(), "-solve", "-show", "none"}
    );
    REQUIRE(result.has_value());
    const auto name = entry.path().stem().string();
    if (name.starts_with("errors")) {
      CHECK(result->exit_code == 1);
      CHECK(result->error_output.contains("error"));
    } else {
      CHECK(result->exit_code == 0);
      CHECK(
          result->standard_output.contains("unsatisfiable") ==
          name.starts_with("unsatisfiable")
      );
    }
  }
  CHECK(example_count > 0);
}

}  // namespace
