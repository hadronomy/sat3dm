#include "dm/instance.h"

#include <cstdint>
#include <expected>
#include <optional>
#include <utility>
#include <vector>

namespace dm {

/** Constructs a VerifiedMatching only after Check() confirms exact coverage. */
struct CheckAccess {
  static VerifiedMatching Make(Matching ids) {
    return VerifiedMatching(std::move(ids));
  }
};

namespace {

/** Tracks the first triple to cover each element of one set. */
template <typename Element>
class Cover {
 public:
  explicit Cover(std::uint32_t q) : owners_(q) {}

  /**
   * On the first selection that covers an element, stores its triple ID and
   * returns `std::nullopt`. Later selections return that first ID.
   */
  std::optional<TripleId> Take(Element element, TripleId id) {
    auto& owner = owners_[std::to_underlying(element)];
    if (owner) return owner;
    owner = id;
    return std::nullopt;
  }

  std::optional<Element> FirstFree() const {
    for (std::uint32_t index = 0; index < owners_.size(); ++index) {
      if (!owners_[index]) return Element{index};
    }
    return std::nullopt;
  }

 private:
  std::vector<std::optional<TripleId>> owners_;
};

}  // namespace

std::expected<VerifiedMatching, Violation> Check(
    const Instance& instance,
    Matching matching
) {
  for (const TripleId id : matching) {
    if (std::to_underlying(id) >= instance.triples().size()) {
      return std::unexpected(UnknownTriple{.id = id});
    }
  }
  Cover<W> w(instance.q());
  Cover<X> x(instance.q());
  Cover<Y> y(instance.q());
  for (const TripleId id : matching) {
    const Triple& triple = instance[id];
    if (const auto first = w.Take(triple.w, id)) {
      return std::unexpected(CoveredTwice{triple.w, *first, id});
    }
    if (const auto first = x.Take(triple.x, id)) {
      return std::unexpected(CoveredTwice{triple.x, *first, id});
    }
    if (const auto first = y.Take(triple.y, id)) {
      return std::unexpected(CoveredTwice{triple.y, *first, id});
    }
  }
  if (const auto free = w.FirstFree()) return std::unexpected(Uncovered{*free});
  if (const auto free = x.FirstFree()) return std::unexpected(Uncovered{*free});
  if (const auto free = y.FirstFree()) return std::unexpected(Uncovered{*free});
  return CheckAccess::Make(std::move(matching));
}

}  // namespace dm
