#ifndef SAT3DM_DIAGNOSTICS_DIAGNOSTIC_H_
#define SAT3DM_DIAGNOSTICS_DIAGNOSTIC_H_

#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "diagnostics/source.h"

/**
 * Builds and displays diagnostics, which are structured reports of input
 * errors.
 *
 * The parser collects reports in a DiagnosticSet. diag::Render() writes
 * them with excerpts from the input. Run `sat3dm explain E0005` to look up
 * a diagnostic code, such as the code for a clause with the wrong length.
 */
namespace diag {

/** A source span to mark, with an optional label message. */
struct Label {
  /** The byte range to mark. The renderer clips the mark at the line end. */
  SourceSpan span;
  /** The text beside the pointer. An empty message leaves the mark in place. */
  std::string message;
};

/** A report of one input error, with source labels and notes. */
struct Diagnostic {
  /** The diagnostic code that identifies the kind of input error. */
  std::string code;
  /** The text shown in this report's heading beside the code. */
  std::string message;
  /** Source spans that mark the error or give related context. */
  std::vector<Label> labels;
  /** Extra text below the source excerpt, such as advice on a repair. */
  std::vector<std::string> notes;
};

/** Holds diagnostics in collection order and keeps repeats. */
struct DiagnosticSet {
  /** The reports as collected, before Render() filters and groups them. */
  std::vector<Diagnostic> items;
};

/**
 * Builds one diagnostic. Chain Label() and Note() calls, then call Emit()
 * to move the report into a diagnostic set.
 *
 * This example adds one report with a label on `-5`.
 *
 * ```cpp
 * const auto source =
 *     diag::SourceFile::From("input.cnf", "p cnf 3 1\n1 -5 3 0\n");
 * const auto span = source.SpanOf(source.Line(2).substr(2, 2));
 * diag::DiagnosticSet diagnostics;
 * diag::Error("E0008", "unknown variable")
 *     .Label(span, "the problem line declares only 3 variables")
 *     .Emit(diagnostics);
 * const auto count = diagnostics.items.size();  // 1
 * ```
 */
class DiagnosticBuilder {
 public:
  /**
   * Starts a diagnostic with no labels and no notes.
   *
   * @param code The code to store. For parser errors, use a code that
   *     diag::Explain() recognizes.
   * @param message A short statement of the error.
   */
  DiagnosticBuilder(std::string code, std::string message)
      : diagnostic_{
            .code = std::move(code),
            .message = std::move(message),
            .labels = {},
            .notes = {},
        } {}

  /**
   * Adds a mark to the source excerpt for this diagnostic.
   *
   * @param span A byte range in the source file that the renderer will use.
   * @param message The label message. Pass an empty string for a mark alone.
   * @return This builder.
   */
  DiagnosticBuilder& Label(SourceSpan span, std::string message) {
    diagnostic_.labels.push_back({.span = span, .message = std::move(message)});
    return *this;
  }

  /**
   * Adds a note to display below the source excerpt.
   *
   * @param note Extra text for the report. A note has no source span.
   * @return This builder.
   */
  DiagnosticBuilder& Note(std::string note) {
    diagnostic_.notes.push_back(std::move(note));
    return *this;
  }

  /**
   * Appends the diagnostic to the set by moving it out of the builder.
   * Finish using the builder after this call.
   *
   * @param diagnostics The destination diagnostic set.
   */
  void Emit(DiagnosticSet& diagnostics) {
    diagnostics.items.push_back(std::move(diagnostic_));
  }

 private:
  Diagnostic diagnostic_;
};

/**
 * Starts a diagnostic with a code and a message.
 * A code stays the same across reports of the same kind of error, so a
 * reader can look it up with `sat3dm explain E0005`, for example.
 *
 * @param code The diagnostic code to store. Use a code from diag::Explain()
 *     for a parser error.
 * @param message The text to show in this report's heading.
 * @return A builder ready to collect labels and notes.
 */
[[nodiscard]] DiagnosticBuilder Error(std::string code, std::string message);

/** The registry's title and repair hint for one diagnostic code. */
struct CodeInfo {
  /** The code, such as `E0005`. */
  std::string_view code;
  /** The registry's title. Diagnostic::message holds each report's text. */
  std::string_view title;
  /** The registry's advice on how to correct this kind of error. */
  std::string_view hint;
};

/**
 * Looks up a diagnostic code by exact match.
 *
 * @param code The code to look up, for example `E0005`.
 * @return The registry entry with its title and hint, or `std::nullopt` if
 *     the registry has no entry for @p code.
 */
[[nodiscard]] std::optional<CodeInfo> Explain(std::string_view code);

}  // namespace diag

#endif  // SAT3DM_DIAGNOSTICS_DIAGNOSTIC_H_
