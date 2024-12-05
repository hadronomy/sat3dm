#ifndef SAT3DM_SRC_TERMINAL_CAPABILITIES_H_
#define SAT3DM_SRC_TERMINAL_CAPABILITIES_H_

namespace terminal {

/** Selects standard output or standard error. */
enum class OutputStream { kStdout, kStderr };

/**
 * Records whether a standard stream goes to a terminal and whether the
 * program uses UTF-8 symbols and color for that stream.
 */
struct Capabilities {
  /** True if the stream is connected to a terminal (a tty). */
  bool tty;
  /** True if the environment selects UTF-8 or sets no locale. */
  bool utf8;
  /** True if the stream is a terminal and the environment permits color. */
  bool color;
};

/**
 * Returns the display policy for a standard stream. The first call checks
 * both streams and caches the results for the life of the process.
 *
 * A stream can use color if it is connected to a terminal, `NO_COLOR` is
 * unset or empty, and `TERM` differs from `dumb` or is unset. The UTF-8
 * decision applies even when the stream goes to a file. The function uses
 * the first nonempty value of `LC_ALL`, `LC_CTYPE`, and `LANG`, in that
 * order. It selects UTF-8 if the value contains `utf-8` or `utf8`, ignoring
 * case. If all three values are absent or empty, it selects UTF-8.
 *
 * @param stream Standard output or standard error.
 * @return A reference to the cached capabilities of @p stream.
 */
[[nodiscard]] const Capabilities& CapabilitiesFor(OutputStream stream);

}  // namespace terminal

#endif  // SAT3DM_SRC_TERMINAL_CAPABILITIES_H_
