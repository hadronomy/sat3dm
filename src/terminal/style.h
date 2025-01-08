#ifndef SAT3DM_SRC_TERMINAL_STYLE_H_
#define SAT3DM_SRC_TERMINAL_STYLE_H_

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

#include "terminal/capabilities.h"

/** Formats text for standard streams and files. */
namespace terminal {

/**
 * Names the role of text so Style can choose its formatting. With color
 * enabled, a tone can select a terminal color or a text attribute such
 * as bold.
 */
enum class Tone {
  /** Text that needs no formatting. */
  kPlain,
  /** Values that stand out, such as a final triple count. */
  kStrong,
  /** Supporting text such as counts in section headings. */
  kMuted,
  /** Section headings. */
  kHeading,
  /** Names such as command options and elements of $`W`$. */
  kAccent,
  /** Names of elements of $`X`$ in a triple. */
  kSecondary,
  /** Names of elements of $`Y`$ in a triple. */
  kTertiary,
  /** The program name and project link. */
  kBrand,
  /** A positive result, such as a satisfying assignment. */
  kGood,
  /** An error or a negative result, such as an unsatisfiable formula. */
  kBad,
};

/** Holds the symbols that differ between Unicode and ASCII output. */
struct Glyphs {
  /** A narrow no-break space in Unicode, or a regular space in ASCII. */
  std::string_view digit_group;
  /** Marks omitted text with `…` in Unicode or `...` in ASCII. */
  std::string_view ellipsis;
};

/**
 * Holds formatted text and the width that the formatter uses to align it.
 * Style::Span() counts one column per UTF-8 code point in the input and
 * leaves out the escape sequences it adds. This convention can differ
 * from the terminal's width for combining marks and wide characters.
 */
struct Styled {
  /** The text, including any terminal formatting sequences. */
  std::string text;
  /** The column count to use for alignment. */
  std::size_t width = 0;

  /**
   * Appends the other text and adds its width to the stored width.
   *
   * @param other The text and width to append.
   * @return A reference to this object.
   */
  Styled& operator+=(const Styled& other);
};

/**
 * Joins two pieces of styled text and adds their stored widths.
 *
 * @param left The first piece.
 * @param right The second piece.
 * @return The combined text and width.
 */
[[nodiscard]] Styled operator+(Styled left, const Styled& right);

/** Controls color and the choice of Unicode or ASCII output symbols. */
class Style {
 public:
  /**
   * Selects color and symbols for a standard stream. CapabilitiesFor()
   * checks the terminal connection and the environment. If the environment
   * sets no locale, the style uses Unicode.
   *
   * @param stream Standard output or standard error.
   * @return A style based on the cached capabilities of @p stream.
   */
  [[nodiscard]] static Style For(OutputStream stream);

  /** @return A style with Unicode symbols and color disabled. */
  [[nodiscard]] static Style Plain();

  /**
   * Applies terminal formatting for the role of the text.
   *
   * @param tone The role that selects the formatting.
   * @param text The input text.
   * @return The text with terminal formatting sequences, or a copy of the
   *     input if color is off, the tone is Tone::kPlain, or the text is empty.
   */
  [[nodiscard]] std::string Paint(Tone tone, std::string_view text) const;

  /**
   * Formats text and records its width for alignment. The width counts
   * one column per UTF-8 code point in the input. Escape sequences already
   * in the input count toward the width. Sequences added by Paint() do not.
   *
   * @param tone The role that selects the formatting.
   * @param text The input text, in UTF-8.
   * @return The formatted text and the measured width.
   */
  [[nodiscard]] Styled Span(Tone tone, std::string_view text) const;

  /**
   * Formats a number in decimal. It leaves numbers with up to four digits
   * ungrouped. For longer numbers, it groups the digits in threes from the
   * right with a narrow no-break space in Unicode or a space in ASCII.
   * For example, `10000` becomes `10 000` in Unicode output.
   *
   * @param value The number to format.
   * @return The decimal digits with any group separators.
   */
  [[nodiscard]] std::string Number(std::uint64_t value) const;

  // NOLINTBEGIN(readability-identifier-naming): Google style accessors.
  /** @return The symbols for this style, in Unicode or ASCII. */
  [[nodiscard]] const Glyphs& glyphs() const { return *glyphs_; }

  /** @return True if this style uses Unicode symbols. */
  [[nodiscard]] bool unicode() const { return unicode_; }

  // NOLINTEND(readability-identifier-naming)

 private:
  Style(bool color, bool unicode);

  bool color_;
  bool unicode_;
  const Glyphs* glyphs_;
};

/**
 * Pads plain text with trailing spaces to a minimum width. The formatter
 * counts one column per UTF-8 code point.
 *
 * @param text The plain text, in UTF-8.
 * @param width The minimum width in columns.
 * @return A padded copy, or an unchanged copy if the text is already at
 *     least @p width columns wide.
 */
[[nodiscard]] std::string PadRight(std::string_view text, std::size_t width);

/**
 * Pads styled text with trailing spaces to a minimum width. The formatter
 * uses the stored width to decide how many spaces to add.
 *
 * @param text The formatted text and its stored width.
 * @param width The minimum width in columns.
 * @return A padded copy, or an unchanged copy if the stored width is at
 *     least @p width.
 */
[[nodiscard]] std::string PadRight(const Styled& text, std::size_t width);

}  // namespace terminal

#endif  // SAT3DM_SRC_TERMINAL_STYLE_H_
