#include <sstream>

#include <catch2/catch_test_macros.hpp>

#include "diagnostics/diagnostic.h"
#include "diagnostics/render.h"
#include "diagnostics/source.h"
#include "terminal/style.h"

namespace {

const terminal::Style kPlain = terminal::Style::Plain();

TEST_CASE(
    "Plain diagnostics show source labels without terminal escape codes",
    "[presentation][diagnostics]"
) {
  auto source = diag::SourceFile::From("test.cnf", "p cnf 1 1\n1 -2 3 0\n");
  diag::DiagnosticSet diagnostics;
  diag::Error("E0008", "unknown variable")
      .Label({13, 15}, "the problem line declares only 1 variable")
      .Note("increase the variable count on the problem line")
      .Emit(diagnostics);
  std::ostringstream output;
  diag::Render(
      output,
      source,
      diagnostics,
      {.color = diag::ColorMode::kNever, .charset = diag::CharSet::kAscii}
  );
  CHECK(output.str().contains("E0008"));
  CHECK(output.str().contains("test.cnf"));
  CHECK(output.str().contains("only 1 variable"));
  CHECK(!output.str().contains('\x1b'));
}

TEST_CASE(
    "Plain styles keep Unicode symbols and omit terminal escape codes",
    "[presentation][style]"
) {
  CHECK(kPlain.Paint(terminal::Tone::kBad, "unsatisfiable") == "unsatisfiable");
  CHECK(kPlain.glyphs().ellipsis == "…");
  CHECK(terminal::PadRight("ū₁", 4) == "ū₁  ");
  CHECK(
      terminal::PadRight(kPlain.Span(terminal::Tone::kAccent, "a₁"), 3) == "a₁ "
  );
}

TEST_CASE(
    "The formatter groups numbers with five or more digits in threes",
    "[presentation][style]"
) {
  CHECK(kPlain.Number(0) == "0");
  CHECK(kPlain.Number(9999) == "9999");
  CHECK(kPlain.Number(10000) == "10\u202F000");
  CHECK(kPlain.Number(805306852) == "805\u202F306\u202F852");
  CHECK(
      kPlain.Number(18446744073709551615U) ==
      "18\u202F446\u202F744\u202F073\u202F709\u202F551\u202F615"
  );
}

}  // namespace
