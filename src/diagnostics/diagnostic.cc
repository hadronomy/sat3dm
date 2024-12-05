#include "diagnostics/diagnostic.h"

#include <algorithm>
#include <array>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace diag {

namespace {

constexpr std::array<CodeInfo, 9> kCodes{{
    {"E0001",
     "missing problem line",
     "Write 'p cnf <variables> <clauses>' before the first clause."},
    {"E0002",
     "invalid problem line",
     "Write 'p cnf', the number of variables, and the number of clauses."},
    {"E0003",
     "repeated problem line",
     "Keep only one problem line. Put it before the clauses."},
    {"E0004",
     "invalid literal",
     "Write each literal as a nonzero integer. End each clause with 0."},
    {"E0005",
     "clause must contain exactly three literals",
     "Add or remove literals so the clause has exactly three."},
    {"E0006", "clause lacks a final 0", "End the last clause with 0."},
    {"E0007",
     "wrong number of clauses",
     "Set the clause count on the problem line to the number of clauses in the "
     "file."},
    {"E0008",
     "unknown variable",
     "Use variable numbers from 1 to the variable count on the problem line."},
    {"E0009",
     "repeated literal",
     "Replace the repeated literal with a distinct literal."},
}};

}  // namespace

DiagnosticBuilder Error(std::string code, std::string message) {
  return {std::move(code), std::move(message)};
}

std::optional<CodeInfo> Explain(std::string_view code) {
  const auto* entry = std::ranges::find(kCodes, code, &CodeInfo::code);
  if (entry == kCodes.end()) return std::nullopt;
  return *entry;
}

}  // namespace diag
