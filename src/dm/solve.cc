#include "dm/solve.h"

#include <cstddef>
#include <cstdint>
#include <limits>
#include <utility>
#include <vector>

#include "dm/instance.h"

namespace dm {

namespace {

/**
 * Stores the links for Algorithm X in arrays. Each node is one entry in
 * those arrays, and the links store node indices.
 *
 * The root at index 0 anchors the list of uncovered elements. The next
 * $`3q`$ nodes are item headers, one per element, where $`q`$ is the size of
 * one set. Each header anchors the list of available triples for its element.
 * The remaining nodes are in groups of three, one group per triple in ID
 * order. That fixed size lets Next() find neighboring nodes by index.
 */
class ExactCover {
 public:
  explicit ExactCover(const Instance& instance)
      : items_(3 * static_cast<std::size_t>(instance.q())) {
    const std::size_t nodes = items_ + 1 + 3 * instance.triples().size();
    left_.resize(items_ + 1);
    right_.resize(items_ + 1);
    length_.resize(items_ + 1);
    top_.resize(nodes);
    up_.resize(nodes);
    down_.resize(nodes);
    for (std::size_t item = 0; item <= items_; ++item) {
      left_[item] = Index(item == 0 ? items_ : item - 1);
      right_[item] = Index(item == items_ ? 0 : item + 1);
      up_[item] = down_[item] = Index(item);
    }
    const std::uint32_t q = instance.q();
    std::size_t node = items_ + 1;
    for (const Triple& triple : instance.triples()) {
      Append(node++, 1 + std::to_underlying(triple.w));
      Append(node++, 1 + q + std::to_underlying(triple.x));
      Append(node++, 1 + 2 * q + std::to_underlying(triple.y));
    }
  }

  SolveResult Run(std::uint64_t max_choices) {
    std::vector<std::uint32_t> chosen;
    std::uint64_t choices = 0;
    while (right_[0] != 0) {
      std::uint32_t item = ChooseItem();
      Cover(item);
      std::uint32_t node = down_[item];
      while (node == item) {
        Uncover(item);
        if (chosen.empty()) return NoMatching{};
        node = chosen.back();
        chosen.pop_back();
        UncoverOthers(node);
        item = top_[node];
        node = down_[node];
      }
      if (choices == max_choices) return LimitReached{.limit = max_choices};
      ++choices;
      CoverOthers(node);
      chosen.push_back(node);
    }
    Matching matching;
    matching.reserve(chosen.size());
    for (const std::uint32_t node : chosen) {
      matching.push_back(TripleId{Index((node - items_ - 1) / 3)});
    }
    return Found{.matching = std::move(matching)};
  }

 private:
  static std::uint32_t Index(std::size_t value) {
    return static_cast<std::uint32_t>(value);
  }

  void Append(std::size_t node, std::size_t item) {
    const std::uint32_t last = up_[item];
    top_[node] = Index(item);
    up_[node] = last;
    down_[node] = Index(item);
    down_[last] = Index(node);
    up_[item] = Index(node);
    ++length_[item];
  }

  /** Selects the first uncovered element with the fewest available triples. */
  [[nodiscard]] std::uint32_t ChooseItem() const {
    std::uint32_t best = right_[0];
    for (std::uint32_t item = best; item != 0; item = right_[item]) {
      if (length_[item] < length_[best]) best = item;
      if (length_[best] == 0) break;
    }
    return best;
  }

  /**
   * Moves `step` places forward within one triple and wraps at its end.
   * `node` must be a triple node, with an index above the item headers.
   */
  [[nodiscard]] std::uint32_t Next(
      std::uint32_t node,
      std::uint32_t step
  ) const {
    const std::uint32_t offset = node - Index(items_) - 1;
    return node - offset % 3 + (offset % 3 + step) % 3;
  }

  void Hide(std::uint32_t node) {
    for (const std::uint32_t step : {1U, 2U}) {
      const std::uint32_t other = Next(node, step);
      down_[up_[other]] = down_[other];
      up_[down_[other]] = up_[other];
      --length_[top_[other]];
    }
  }

  void Unhide(std::uint32_t node) {
    for (const std::uint32_t step : {2U, 1U}) {
      const std::uint32_t other = Next(node, step);
      down_[up_[other]] = other;
      up_[down_[other]] = other;
      ++length_[top_[other]];
    }
  }

  void Cover(std::uint32_t item) {
    for (std::uint32_t node = down_[item]; node != item; node = down_[node]) {
      Hide(node);
    }
    right_[left_[item]] = right_[item];
    left_[right_[item]] = left_[item];
  }

  void Uncover(std::uint32_t item) {
    right_[left_[item]] = item;
    left_[right_[item]] = item;
    for (std::uint32_t node = up_[item]; node != item; node = up_[node]) {
      Unhide(node);
    }
  }

  void CoverOthers(std::uint32_t node) {
    Cover(top_[Next(node, 1)]);
    Cover(top_[Next(node, 2)]);
  }

  void UncoverOthers(std::uint32_t node) {
    Uncover(top_[Next(node, 2)]);
    Uncover(top_[Next(node, 1)]);
  }

  std::size_t items_;
  std::vector<std::uint32_t> left_;
  std::vector<std::uint32_t> right_;
  std::vector<std::uint32_t> length_;
  std::vector<std::uint32_t> top_;
  std::vector<std::uint32_t> up_;
  std::vector<std::uint32_t> down_;
};

}  // namespace

SolveResult Solve(const Instance& instance, std::uint64_t max_choices) {
  const std::uint64_t nodes =
      1 + 3 * (std::uint64_t{instance.q()} + instance.triples().size());
  if (nodes > std::numeric_limits<std::uint32_t>::max()) {
    return TooLarge{.nodes = nodes};
  }
  return ExactCover(instance).Run(max_choices);
}

}  // namespace dm
