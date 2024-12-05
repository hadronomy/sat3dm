#ifndef SAT3DM_DIAGNOSTICS_SOURCE_H_
#define SAT3DM_DIAGNOSTICS_SOURCE_H_

#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace diag {

/** The byte offsets [lo, hi) into the text of a SourceFile. */
struct SourceSpan {
  /** The offset of the first byte. */
  std::size_t lo = 0;
  /** The offset after the last byte. */
  std::size_t hi = 0;

  /** @return True if the end offset is at or before the start offset. */
  [[nodiscard]] bool Empty() const { return lo >= hi; }
};

/** An input file and the byte offsets of its lines. */
struct SourceFile {
  /** The name that diagnostics show. */
  std::string filename;
  /** The contents of the file. */
  std::string text;
  /** The byte offset where each line starts. */
  std::vector<std::size_t> line_starts;

  /**
   * Makes a source file and finds where its lines start.
   *
   * @param filename The name that diagnostics show.
   * @param text The contents of the file.
   * @return The source file.
   */
  [[nodiscard]] static SourceFile From(std::string filename, std::string text);

  /** @return The number of lines. */
  [[nodiscard]] std::size_t LineCount() const;

  /**
   * Finds the line and column of a byte offset.
   *
   * @param offset A byte offset into #text. The function treats any offset
   *     beyond the text as the offset at the end.
   * @return The line number and byte column, both starting at 1.
   */
  [[nodiscard]] std::pair<std::size_t, std::size_t> LineColumn(
      std::size_t offset
  ) const;

  /**
   * Finds the text of one line.
   *
   * @param number The line number, starting at 1.
   * @return A view into #text without the line terminator, or an empty view if
   *     the line does not exist.
   */
  [[nodiscard]] std::string_view Line(std::size_t number) const;

  /**
   * Finds the span of a part of the text.
   *
   * @param part A view into #text.
   * @return The byte offsets of @p part.
   */
  [[nodiscard]] SourceSpan SpanOf(std::string_view part) const;
};

}  // namespace diag

#endif  // SAT3DM_DIAGNOSTICS_SOURCE_H_
