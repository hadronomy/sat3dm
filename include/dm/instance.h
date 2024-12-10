#ifndef SAT3DM_DM_INSTANCE_H_
#define SAT3DM_DM_INSTANCE_H_

#include <cstdint>
#include <expected>
#include <span>
#include <utility>
#include <variant>
#include <vector>

/**
 * Three-dimensional matching (3DM) asks whether allowed triples can cover
 * every element exactly once.
 *
 * The elements belong to three disjoint sets, $`W`$, $`X`$, and $`Y`$,
 * with $`q`$ elements each. An allowed triple contains one element from each
 * set. A matching uses $`q`$ such triples to cover all three sets. If the
 * sets are empty, the empty selection is a matching.
 */
namespace dm {

/**
 * An element of the first set, identified by its 0-based index.
 * The same index in X or Y names a different element.
 */
enum class W : std::uint32_t {};

/**
 * An element of the second set, identified by its 0-based index.
 * The same index in W or Y names a different element.
 */
enum class X : std::uint32_t {};

/**
 * An element of the third set, identified by its 0-based index.
 * The same index in W or X names a different element.
 */
enum class Y : std::uint32_t {};

/** An element with its set type (W, X, or Y) and its 0-based index. */
using Element = std::variant<W, X, Y>;

/**
 * Holds one element from each set, in W, X, Y order. To use the triple in an
 * instance, give each element an index below that instance's set size.
 */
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

/** A candidate matching, stored as a list of triple IDs for dm::Check(). */
using Matching = std::vector<TripleId>;

/**
 * Holds the common size of the three element sets and the allowed triples.
 *
 * Every element index must be below q(). The triple list keeps input order,
 * so two identical triples at different positions have different triple IDs.
 */
class Instance {
 public:
  /**
   * Builds a 3DM instance and takes ownership of the triple list.
   *
   * @param q The size of each of $`W`$, $`X`$, and $`Y`$.
   * @param triples The allowed triples in order of triple ID, starting at 0.
   * @pre Every element in @p triples has an index below @p q. The constructor
   *     relies on the caller for this bound.
   */
  Instance(std::uint32_t q, std::vector<Triple> triples)
      : q_(q), triples_(std::move(triples)) {}

  // NOLINTBEGIN(readability-identifier-naming): Google style accessors.
  /** @return The size $`q`$ of each of $`W`$, $`X`$, and $`Y`$. */
  [[nodiscard]] std::uint32_t q() const { return q_; }

  /** @return A view of this instance's triples, in order of triple ID. */
  [[nodiscard]] std::span<const Triple> triples() const { return triples_; }

  // NOLINTEND(readability-identifier-naming)

  /**
   * Reads a triple by its 0-based ID.
   *
   * @param id A triple ID below the number of triples.
   * @return A reference into this instance's triple list.
   */
  [[nodiscard]] const Triple& operator[](TripleId id) const {
    return triples_[std::to_underlying(id)];
  }

 private:
  std::uint32_t q_;
  std::vector<Triple> triples_;
};

/**
 * A matching that Check() accepts for a specific instance.
 *
 * The matching holds the selected IDs. The caller must keep track of the
 * instance and use the matching with that instance.
 */
class VerifiedMatching {
 public:
  /**
   * @return A view of the stored IDs in the order given to Check().
   */
  // NOLINTNEXTLINE(readability-identifier-naming): Google style accessor.
  [[nodiscard]] std::span<const TripleId> ids() const { return ids_; }

 private:
  explicit VerifiedMatching(Matching ids) : ids_(std::move(ids)) {}

  friend struct CheckAccess;

  Matching ids_;
};

/** A triple ID at or above the number of triples in the instance. */
struct UnknownTriple {
  /** The unknown triple ID. */
  TripleId id;
};

/** The first element that no selection in the candidate matching covers. */
struct Uncovered {
  /** The lowest uncovered index in the first affected set in W, X, Y order. */
  Element element;
};

/**
 * Identifies an element that two selections cover. The selections can
 * have the same triple ID.
 */
struct CoveredTwice {
  /** The element. */
  Element element;
  /** The triple ID at the earlier selection in the candidate matching. */
  TripleId first;
  /** The triple ID at the later selection in the candidate matching. */
  TripleId second;
};

/** The first matching violation that dm::Check() finds. */
using Violation = std::variant<UnknownTriple, Uncovered, CoveredTwice>;

/**
 * Checks that the triples selected by a list of IDs cover every element
 * exactly once.
 *
 * The check first looks for unknown IDs in list order. It then visits the
 * selected triples in list order and checks W, X, then Y in each triple for
 * repeated coverage. If there are no repeats, it checks for uncovered
 * elements in W, X, Y order, starting at index 0 in each set.
 *
 * If the IDs are valid, more than $`q`$ selections must repeat an element.
 * Fewer than $`q`$ selections leave an element uncovered and can still
 * repeat an element. The check takes $`O(q + k)`$ time, where $`q`$ is the
 * size of one element set and $`k`$ is the number of IDs in the list.
 *
 * @param instance The instance that the triples come from.
 * @param matching The candidate matching as a list of triple IDs.
 * @return A VerifiedMatching that the caller must use with @p instance, or
 *     the first matching violation.
 */
[[nodiscard]] std::expected<VerifiedMatching, Violation> Check(
    const Instance& instance,
    Matching matching
);

}  // namespace dm

#endif  // SAT3DM_DM_INSTANCE_H_
