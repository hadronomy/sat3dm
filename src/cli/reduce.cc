#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <format>
#include <limits>
#include <memory>
#include <ostream>
#include <print>
#include <variant>

#include <CLI/CLI.hpp>

#include "cli/commands.h"
#include "cli/io.h"
#include "dm/instance.h"
#include "dm/solve.h"
#include "reduce/reduction.h"
#include "reduce/render.h"
#include "sat/dimacs.h"
#include "sat/formula.h"
#include "terminal/style.h"

namespace cli {

namespace {

struct ReduceOptions {
  std::filesystem::path in;
  bool solve = false;
  reduce::Listing show = reduce::Listing::kGadgets;
  std::size_t limit = 200;
  /**
   * At 12 bytes per triple, the default capacity needs about 120 MB
   * for the triples alone. The solver allocates its own search storage.
   */
  std::uint64_t max_triples = 10'000'000;
  std::uint64_t max_choices = 10'000'000;
  std::filesystem::path out;
  bool verbose = false;
};

/**
 * Searches for a matching and, if it finds one, checks the matching and
 * the assignment it gives. A completed search with no matching reports
 * `unsatisfiable` and returns 0. If the instance is too large for the solver,
 * or the search needs another choice beyond its limit, it reports an error
 * and returns 1 without a verdict.
 */
int Solve(
    const reduce::Reduction& reduction,
    const ReduceOptions& options,
    std::ostream& output,
    const terminal::Style& style
) {
  const auto result = dm::Solve(reduction.instance(), options.max_choices);
  if (const auto* large = std::get_if<dm::TooLarge>(&result)) {
    ReportError(
        std::format(
            "the instance needs {} search nodes, but the solver supports at "
            "most {}. Use a smaller formula.",
            style.Number(large->nodes),
            style.Number(std::numeric_limits<std::uint32_t>::max())
        )
    );
    return 1;
  }
  if (const auto* reached = std::get_if<dm::LimitReached>(&result)) {
    ReportError(
        std::format(
            "the search reached the limit of {} choices. Increase -max-choices "
            "to allow more choices.",
            style.Number(reached->limit)
        )
    );
    return 1;
  }
  const auto* found = std::get_if<dm::Found>(&result);
  if (found == nullptr) {
    std::println(
        output,
        "{}: {}",
        style.Paint(terminal::Tone::kBad, "unsatisfiable"),
        style.Paint(
            terminal::Tone::kMuted,
            "no matching exists, so no assignment satisfies every clause"
        )
    );
    return 0;
  }
  const auto matching = dm::Check(reduction.instance(), found->matching);
  if (!matching) {
    ReportError(
        std::format(
            "the solver returned an invalid matching: {}",
            reduce::FormatViolation(reduction, matching.error(), style)
        )
    );
    return 1;
  }
  reduce::WriteMatching(output, reduction, *matching, options.limit, style);
  std::println(output);
  const auto model =
      sat::Check(reduction.formula(), reduction.Backward(*matching));
  if (!model) {
    ReportError(
        std::format(
            "the assignment from the matching does not satisfy clause {}",
            model.error().clause + 1
        )
    );
    return 1;
  }
  reduce::WriteModel(output, *model, style);
  return 0;
}

int RunReduce(const ReduceOptions& options) {
  const auto source = ReadSource(options.in);
  if (!source) {
    ReportError(source.error());
    return 1;
  }
  const auto formula = sat::ParseDimacs(*source);
  if (!formula) {
    ReportDiagnostics(*source, formula.error(), options.verbose);
    return 1;
  }
  auto destination = Output::Open(options.out);
  if (!destination) {
    ReportError(destination.error());
    return 1;
  }
  std::ostream& output = destination->Stream();
  const auto& style = destination->style();
  reduce::WriteFormula(output, *formula, style);
  std::println(output);
  reduce::WriteSize(output, reduce::Measure(*formula), style);
  const auto reduction = reduce::Reduce(*formula, options.max_triples);
  if (!reduction) {
    ReportError(
        std::format(
            "the 3DM instance exceeds a triple limit. The -max-triples value "
            "is {}. The program supports at most {} triples. Increase "
            "-max-triples if the instance fits that limit.",
            style.Number(reduction.error().limit),
            style.Number(std::numeric_limits<std::uint32_t>::max())
        )
    );
    return 1;
  }
  if (options.show != reduce::Listing::kNone) {
    std::println(output);
    reduce::WriteTriples(
        output,
        *reduction,
        options.show,
        options.limit,
        style
    );
  }
  if (!options.solve) return 0;
  std::println(output);
  return Solve(*reduction, options, output, style);
}

}  // namespace

void RegisterReduce(CLI::App& app, int& exit_code) {
  auto& command = AddCommand(
      app,
      "reduce",
      "Reduce a 3SAT formula to three-dimensional matching (3DM)",
      {"sat3dm reduce -in examples/satisfiable.cnf",
       "sat3dm reduce -in examples/satisfiable.cnf -solve -show none",
       "sat3dm reduce -in examples/unsatisfiable.cnf -solve"}
  );
  auto options = std::make_shared<ReduceOptions>();
  command.add_option("-in", options->in, "3SAT formula in DIMACS CNF")
      ->required()
      ->check(CLI::ExistingFile.description(""))
      ->type_name("FILE");
  command.add_flag(
      "-solve",
      options->solve,
      "Search for a matching and use it to find a satisfying assignment"
  );
  command
      .add_option(
          "-show",
          options->show,
          "List T and C with a summary of G, list all triples, or omit the "
          "listing"
      )
      ->transform(
          OneOf<reduce::Listing>(
              {{"gadgets", reduce::Listing::kGadgets},
               {"all", reduce::Listing::kAll},
               {"none", reduce::Listing::kNone}}
          )
      )
      ->type_name("gadgets|all|none")
      ->default_str("gadgets");
  command
      .add_option(
          "-limit",
          options->limit,
          "Maximum number of triples to show in each listing"
      )
      ->check(CLI::PositiveNumber.description(""))
      ->type_name("N")
      ->capture_default_str();
  command
      .add_option(
          "-max-triples",
          options->max_triples,
          "Maximum number of triples in the instance"
      )
      ->check(CLI::PositiveNumber.description(""))
      ->type_name("N")
      ->capture_default_str();
  command
      .add_option(
          "-max-choices",
          options->max_choices,
          "Maximum number of choices the search can try"
      )
      ->check(CLI::PositiveNumber.description(""))
      ->type_name("N")
      ->capture_default_str();
  command.add_option("-out", options->out, "Write the output to a file")
      ->type_name("FILE");
  command.add_flag(
      "-verbose",
      options->verbose,
      "Show each diagnostic in full when several share a code"
  );
  command.callback([options, &exit_code] { exit_code = RunReduce(*options); });
}

}  // namespace cli
