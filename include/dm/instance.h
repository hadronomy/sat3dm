#ifndef SAT3DM_DM_INSTANCE_H_
#define SAT3DM_DM_INSTANCE_H_

#include <cstdint>
#include <expected>
#include <span>
#include <utility>
#include <variant>
#include <vector>

/**
 * Instances and matchings for three-dimensional matching (3DM).
 *
 * An instance has three disjoint sets $`W`$, $`X`$, and $`Y`$, each
 * with $`q`$ elements. It also has a set of triples
 * $`M \subseteq W \times X \times Y`$. A matching covers each element
 * exactly once with $`q`$ triples from $`M`$.
 */
namespace dm {

/**
 * An element of $`W`$, numbered from 0.
 *
 * Each set has its own type, so a triple cannot hold an element of one set in
 * the place of another.
 */
enum class W : std::uint32_t {};

/** An element of $`X`$, numbered from 0. */
enum class X : std::uint32_t {};

/** An element of $`Y`$, numbered from 0. */
enum class Y : std::uint32_t {};

/** An element of any of the three sets. */
using Element = std::variant<W, X, Y>;

/** A triple $`(w, x, y)`$ of $`M \subseteq W \times X \times Y`$. */
struct Triple {
  /** The element of $`W`$. */
  W w;
  /** The element of $`X`$. */
  X x;
  /** The element of $`Y`$. */
  Y y;

  /** Compares the three elements. */
  friend bool operator==(const Triple&, const Triple&) = default;
};

/** The index of a triple in Instance::triples(), starting at 0. */
enum class TripleId : std::uint32_t {};

/** A list of triple IDs to check for a matching. */
using Matching = std::vector<TripleId>;

/**
 * The sets $`W`$, $`X`$, and $`Y`$ of $`q`$ elements each, and the
 * triples $`M`$.
 *
 * @invariant Every element has an index below q(). The instance can contain
 *     duplicate triples.
 */
class Instance {
 public:
  /**
   * Makes an instance.
   *
   * @param q The size of each of $`W`$, $`X`$, and $`Y`$.
   * @param triples The triples $`M`$, with every element below @p q.
   */
  Instance(std::uint32_t q, std::vector<Triple> triples)
      : q_(q), triples_(std::move(triples)) {}

  // NOLINTBEGIN(readability-identifier-naming): Google style accessors.
  /** @return The size $`q`$ of each of $`W`$, $`X`$, and $`Y`$. */
  [[nodiscard]] std::uint32_t q() const { return q_; }

  /** @return The triples $`M`$ in order of triple ID. */
  [[nodiscard]] std::span<const Triple> triples() const { return triples_; }

  // NOLINTEND(readability-identifier-naming)

  /**
   * Finds a triple.
   *
   * @param id A triple ID below the number of triples.
   * @return The triple with ID @p id.
   */
  [[nodiscard]] const Triple& operator[](TripleId id) const {
    return triples_[std::to_underlying(id)];
  }

 private:
  std::uint32_t q_;
  std::vector<Triple> triples_;
};

/**
 * A matching that passes Check() for a specific instance.
 *
 * Callers must use this matching with the instance that Check() examines.
 */
class VerifiedMatching {
 public:
  /**
   * @return The $`q`$ triple IDs in the order that the caller gives to
   *     Check().
   */
  // NOLINTNEXTLINE(readability-identifier-naming): Google style accessor.
  [[nodiscard]] std::span<const TripleId> ids() const { return ids_; }

 private:
  explicit VerifiedMatching(Matching ids) : ids_(std::move(ids)) {}

  friend struct CheckAccess;

  Matching ids_;
};

/** A triple ID outside the range of the instance. */
struct UnknownTriple {
  /** The unknown triple ID. */
  TripleId id;
};

/** An element that no triple of the matching covers. */
struct Uncovered {
  /** The first element that no selected triple covers. */
  Element element;
};

/** An element that two selected triples cover. */
struct CoveredTwice {
  /** The element. */
  Element element;
  /** The earlier of the two triples in the matching. */
  TripleId first;
  /** The later of the two triples in the matching. */
  TripleId second;
};

/** The reason that Check() rejects a list of triples. */
using Violation = std::variant<UnknownTriple, Uncovered, CoveredTwice>;

/**
 * Checks that a set of triples covers each element exactly once.
 *
 * The check takes $`O(q + |\mathit{matching}|)`$ time.
 *
 * More than $`q`$ triples cover at least one element twice. Fewer than
 * $`q`$ triples leave at least one element uncovered.
 *
 * @param instance The instance that the triples come from.
 * @param matching The IDs of the selected triples.
 * @return The matching as a VerifiedMatching, or the first violation. The
 *     check looks for unknown IDs first. It then looks for repeated coverage
 *     in the order of @p matching. It searches $`W`$, $`X`$, and $`Y`$,
 *     in that order, for the first uncovered element.
 */
[[nodiscard]] std::expected<VerifiedMatching, Violation> Check(
    const Instance& instance,
    Matching matching
);

}  // namespace dm

#endif  // SAT3DM_DM_INSTANCE_H_
