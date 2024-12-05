#ifndef SAT3DM_DIAGNOSTICS_DIAGNOSTIC_H_
#define SAT3DM_DIAGNOSTICS_DIAGNOSTIC_H_

#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "diagnostics/source.h"

/**
 * Errors in an input file, with the source lines that cause them.
 *
 * The parser collects diagnostics in a DiagnosticSet. diag::Render() writes
 * them with source excerpts in the style of rustc. Run `sat3dm explain` to
 * look up a stable diagnostic code.
 */
namespace diag {

/** A message attached to a span of the source text. */
struct Label {
  /** The bytes that the renderer underlines. */
  SourceSpan span;
  /** The text below the underline. Empty for an underline without text. */
  std::string message;
};

/** One error in an input file. */
struct Diagnostic {
  /** A stable code, such as `E0005`, that `sat3dm explain` describes. */
  std::string code;
  /** A short statement of the error, in lowercase, without a period. */
  std::string message;
  /** The places in the source that cause the error. */
  std::vector<Label> labels;
  /** Advice that the renderer writes below the source lines. */
  std::vector<std::string> notes;
};

/** The errors in the order that the parser finds them. */
struct DiagnosticSet {
  /** Includes repeated diagnostics for the renderer to group. */
  std::vector<Diagnostic> items;
};

/**
 * Collects labels and notes for one diagnostic.
 *
 * @code{.cpp}
 * diag::Error("E0008", "unknown variable")
 *     .Label(span, "the problem line declares only 3 variables")
 *     .Emit(diagnostics);
 * @endcode
 */
class DiagnosticBuilder {
 public:
  /**
   * Starts a diagnostic with no labels and no notes.
   *
   * @param code A diagnostic code that diag::Explain() recognizes.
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
   * Adds a label.
   *
   * @param span The bytes to underline.
   * @param message The text below the underline.
   * @return This builder for further labels or notes.
   */
  DiagnosticBuilder& Label(SourceSpan span, std::string message) {
    diagnostic_.labels.push_back({.span = span, .message = std::move(message)});
    return *this;
  }

  /**
   * Adds a note below the source lines.
   *
   * @param note Advice on how to correct the error.
   * @return This builder for further labels or notes.
   */
  DiagnosticBuilder& Note(std::string note) {
    diagnostic_.notes.push_back(std::move(note));
    return *this;
  }

  /**
   * Moves the diagnostic into @p diagnostics.
   *
   * @param diagnostics The set to which the builder adds the diagnostic.
   */
  void Emit(DiagnosticSet& diagnostics) {
    diagnostics.items.push_back(std::move(diagnostic_));
  }

 private:
  Diagnostic diagnostic_;
};

/**
 * Starts a diagnostic.
 *
 * @param code A diagnostic code that diag::Explain() recognizes.
 * @param message A short statement of the error.
 * @return A builder that collects labels and notes.
 */
[[nodiscard]] DiagnosticBuilder Error(std::string code, std::string message);

/** What a diagnostic code means. */
struct CodeInfo {
  /** The code, such as `E0005`. */
  std::string_view code;
  /** The error title for this code. */
  std::string_view title;
  /** How to correct the error. */
  std::string_view hint;
};

/**
 * Finds the meaning of a diagnostic code.
 *
 * @param code A code in uppercase, such as `E0005`.
 * @return The title and hint for @p code, or `std::nullopt` for an unknown
 * code.
 */
[[nodiscard]] std::optional<CodeInfo> Explain(std::string_view code);

}  // namespace diag

#endif  // SAT3DM_DIAGNOSTICS_DIAGNOSTIC_H_
