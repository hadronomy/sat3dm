#ifndef SAT3DM_SRC_TERMINAL_STYLE_H_
#define SAT3DM_SRC_TERMINAL_STYLE_H_

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

#include "terminal/capabilities.h"

/** Color and symbols for text that the program writes to a terminal. */
namespace terminal {

/**
 * The meaning of a piece of text.
 *
 * When color is active, each tone that uses color selects a color from the
 * terminal palette.
 */
enum class Tone {
  /** Text without color. */
  kPlain,
  /** The values that the reader looks for first. */
  kStrong,
  /** Labels, counts, and less important details. */
  kMuted,
  /** The titles of the sections of a help page. */
  kHeading,
  /** Names that the reader types or follows, such as commands and options. */
  kAccent,
  /**
   * Names of a second kind beside Tone::kAccent, such as the elements of
   * $`X`$.
   */
  kSecondary,
  /**
   * Names of a third kind beside Tone::kSecondary, such as the elements of
   * $`Y`$.
   */
  kTertiary,
  /** The name of the program. */
  kBrand,
  /** A positive result, such as a satisfying assignment. */
  kGood,
  /** An error or a negative result, such as an unsatisfiable formula. */
  kBad,
};

/** The symbols that change between Unicode and ASCII output. */
struct Glyphs {
  /** Between groups of three digits: a narrow space or a space. */
  std::string_view digit_group;
  /** In place of text that the output leaves out: `…` or `...`. */
  std::string_view ellipsis;
};

/**
 * Text and its width in columns. The width excludes escape codes so that
 * colored text and plain text align.
 */
struct Styled {
  /** The text, with escape codes if the style has color. */
  std::string text;
  /** The width in columns, excluding escape codes. */
  std::size_t width = 0;

  /**
   * Appends @p other.
   *
   * @param other The text to add at the end.
   * @return This text.
   */
  Styled& operator+=(const Styled& other);
};

/**
 * Joins two pieces of styled text.
 *
 * @param left The first part.
 * @param right The second part.
 * @return @p left followed by @p right.
 */
[[nodiscard]] Styled operator+(Styled left, const Styled& right);

/**
 * Color and character set for one output destination.
 */
class Style {
 public:
  /**
   * Finds the style that a standard stream can show.
   *
   * @param stream The stream to examine.
   * @return A style with color if the stream is a terminal that shows color,
   *     and with Unicode if the locale uses UTF-8.
   */
  [[nodiscard]] static Style For(OutputStream stream);

  /** @return A style with Unicode and no color for files and tests. */
  [[nodiscard]] static Style Plain();

  /**
   * Colors text.
   *
   * @param tone The meaning of the text.
   * @param text The text to color.
   * @return @p text in the color of @p tone, or @p text without change if the
   *     style has no color.
   */
  [[nodiscard]] std::string Paint(Tone tone, std::string_view text) const;

  /**
   * Colors text and measures it.
   *
   * @param tone The meaning of the text.
   * @param text The text to color.
   * @return @p text in the color of @p tone, with its width on the screen.
   */
  [[nodiscard]] Styled Span(Tone tone, std::string_view text) const;

  /**
   * Groups the digits of numbers with five or more digits in threes.
   *
   * > For example, `10000` becomes `10 000` in Unicode output.
   *
   * @param value The number to write.
   * @return The digits of @p value.
   */
  [[nodiscard]] std::string Number(std::uint64_t value) const;

  // NOLINTBEGIN(readability-identifier-naming): Google style accessors.
  /** @return The symbols of this style. */
  [[nodiscard]] const Glyphs& glyphs() const { return *glyphs_; }

  /** @return True if the style uses Unicode symbols. */
  [[nodiscard]] bool unicode() const { return unicode_; }

  // NOLINTEND(readability-identifier-naming)

 private:
  Style(bool color, bool unicode);

  bool color_;
  bool unicode_;
  const Glyphs* glyphs_;
};

/**
 * Adds spaces after text up to a width.
 *
 * @param text Plain text, in UTF-8.
 * @param width The number of columns to fill.
 * @return @p text with spaces after it, or @p text alone if it is as wide as
 *     @p width or wider.
 */
[[nodiscard]] std::string PadRight(std::string_view text, std::size_t width);

/**
 * Adds spaces after styled text up to a width.
 *
 * @param text Text that can contain escape codes.
 * @param width The number of columns to fill.
 * @return The styled text with enough trailing spaces to reach @p width,
 *     or the styled text alone if it already fills that width.
 */
[[nodiscard]] std::string PadRight(const Styled& text, std::size_t width);

}  // namespace terminal

#endif  // SAT3DM_SRC_TERMINAL_STYLE_H_
