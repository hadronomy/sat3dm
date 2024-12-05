#ifndef SAT3DM_SRC_TERMINAL_CAPABILITIES_H_
#define SAT3DM_SRC_TERMINAL_CAPABILITIES_H_

namespace terminal {

/** One of the two output streams of the program. */
enum class OutputStream { kStdout, kStderr };

/** What an output stream can show. */
struct Capabilities {
  /** The stream is a terminal. */
  bool tty;
  /** The locale uses UTF-8 or the environment specifies no locale. */
  bool utf8;
  /** The stream is a terminal and the environment permits color. */
  bool color;
};

/**
 * Finds what an output stream can show.
 *
 * The function checks both streams on its first call. A nonempty
 * `NO_COLOR` value or `TERM=dumb` disables color.
 *
 * @param stream The stream to examine.
 * @return What @p stream can show.
 */
[[nodiscard]] const Capabilities& CapabilitiesFor(OutputStream stream);

}  // namespace terminal

#endif  // SAT3DM_SRC_TERMINAL_CAPABILITIES_H_
