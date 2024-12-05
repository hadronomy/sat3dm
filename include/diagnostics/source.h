#ifndef SAT3DM_DIAGNOSTICS_SOURCE_H_
#define SAT3DM_DIAGNOSTICS_SOURCE_H_

#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace diag {

/**
 * A byte range in a source file. The range includes `lo` and stops before
 * `hi`. Both offsets start at byte 0, independent of display columns.
 * An empty span can still anchor a mark at its start offset.
 */
struct SourceSpan {
  /** The offset of the first byte. */
  std::size_t lo = 0;
  /** The offset after the last byte. */
  std::size_t hi = 0;

  /** @return True if the end offset is at or before the start offset. */
  [[nodiscard]] bool Empty() const { return lo >= hi; }
};

/**
 * Owns the input text, its display name, and the byte offset of each line.
 * If you change the text, rebuild the source file with From() so that its
 * line starts still match the text.
 */
struct SourceFile {
  /** The name that diagnostics show. */
  std::string filename;
  /** The contents of the file. */
  std::string text;
  /** The 0-based offset of each line start, in text order. */
  std::vector<std::size_t> line_starts;

  /**
   * Stores the text and records a line start at byte 0 and after each newline.
   * A final newline adds an empty line.
   *
   * @param filename The name that diagnostics show.
   * @param text The contents of the file.
   * @return The source file.
   */
  [[nodiscard]] static SourceFile From(std::string filename, std::string text);

  /**
   * Counts lines. A source file made with From() has at least one line.
   *
   * @return The line count, including an empty line after a final newline.
   */
  [[nodiscard]] std::size_t LineCount() const;

  /**
   * Converts a 0-based byte offset to a 1-based line and byte column.
   *
   * @param offset A byte offset into #text. The function treats any offset
   *     beyond the text as the offset at the end.
   * @return The line number and column, counting bytes from the line start.
   */
  [[nodiscard]] std::pair<std::size_t, std::size_t> LineColumn(
      std::size_t offset
  ) const;

  /**
   * Reads one line without its newline or trailing carriage return.
   *
   * @param number The line number, starting at 1.
   * @return A view into #text. An empty line or a number outside the line
   *     range gives an empty view.
   */
  [[nodiscard]] std::string_view Line(std::size_t number) const;

  /**
   * Converts a view of this file's text to a source span.
   *
   * @param part A view that points into this file's #text, such as a view
   *     from Line() for a valid line number.
   * @return The 0-based byte offsets of the start and end of @p part.
   */
  [[nodiscard]] SourceSpan SpanOf(std::string_view part) const;
};

}  // namespace diag

#endif  // SAT3DM_DIAGNOSTICS_SOURCE_H_
