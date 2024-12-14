#include <bit>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <random>
#include <variant>
#include <vector>

#include <catch2/catch_message.hpp>
#include <catch2/catch_test_macros.hpp>

#include "dm/instance.h"
#include "dm/solve.h"

namespace {

using dm::Instance;
using dm::Triple;
using dm::TripleId;
using dm::W;
using dm::X;
using dm::Y;

Triple T(std::uint32_t w, std::uint32_t x, std::uint32_t y) {
  return {.w = W{w}, .x = X{x}, .y = Y{y}};
}

dm::Matching Ids(std::initializer_list<std::uint32_t> ids) {
  dm::Matching matching;
  for (const auto id : ids) matching.push_back(TripleId{id});
  return matching;
}

/** The triples 0 and 3 form the only matching. */
Instance Small() {
  return Instance(2, {T(0, 0, 0), T(0, 1, 1), T(1, 0, 1), T(1, 1, 1)});
}

/** Searches all sets of q triples as a reference for Solve(). */
bool HasMatching(const Instance& instance) {
  const std::size_t count = instance.triples().size();
  for (std::uint64_t subset = 0; subset < (std::uint64_t{1} << count);
       ++subset) {
    if (static_cast<std::size_t>(std::popcount(subset)) != instance.q()) {
      continue;
    }
    dm::Matching matching;
    for (std::uint32_t id = 0; id < count; ++id) {
      if ((subset >> id & 1U) != 0) matching.push_back(TripleId{id});
    }
    if (dm::Check(instance, matching)) return true;
  }
  return false;
}

TEST_CASE("Check accepts a matching", "[dm]") {
  const auto matching = dm::Check(Small(), Ids({3, 0}));
  REQUIRE(matching.has_value());
  CHECK(matching->ids().size() == 2);
}

TEST_CASE("Check rejects an unknown triple ID", "[dm]") {
  const auto matching = dm::Check(Small(), Ids({0, 4}));
  REQUIRE_FALSE(matching.has_value());
  const auto* unknown = std::get_if<dm::UnknownTriple>(&matching.error());
  REQUIRE(unknown != nullptr);
  CHECK(unknown->id == TripleId{4});
}

TEST_CASE("Check names an element that two triples cover", "[dm]") {
  const auto matching = dm::Check(Small(), Ids({0, 2}));
  REQUIRE_FALSE(matching.has_value());
  const auto* twice = std::get_if<dm::CoveredTwice>(&matching.error());
  REQUIRE(twice != nullptr);
  CHECK(twice->element == dm::Element{X{0}});
  CHECK(twice->first == TripleId{0});
  CHECK(twice->second == TripleId{2});
}

TEST_CASE("Check names an element that no triple covers", "[dm]") {
  const auto matching = dm::Check(Small(), Ids({0}));
  REQUIRE_FALSE(matching.has_value());
  const auto* uncovered = std::get_if<dm::Uncovered>(&matching.error());
  REQUIRE(uncovered != nullptr);
  CHECK(uncovered->element == dm::Element{W{1}});
}

TEST_CASE(
    "Check reports repeated coverage when the list has too many triples",
    "[dm]"
) {
  const auto matching = dm::Check(Small(), Ids({0, 3, 3}));
  REQUIRE_FALSE(matching.has_value());
  CHECK(std::holds_alternative<dm::CoveredTwice>(matching.error()));
}

TEST_CASE("Solve finds the only matching in a small instance", "[dm]") {
  const auto result = dm::Solve(Small(), 100);
  const auto* found = std::get_if<dm::Found>(&result);
  REQUIRE(found != nullptr);
  CHECK(dm::Check(Small(), found->matching).has_value());
}

TEST_CASE("Solve proves that an instance has no matching", "[dm]") {
  const Instance instance(2, {T(0, 0, 0), T(1, 0, 1), T(1, 1, 0)});
  CHECK(std::holds_alternative<dm::NoMatching>(dm::Solve(instance, 100)));
}

TEST_CASE("Solve returns an empty matching for an empty instance", "[dm]") {
  const auto result = dm::Solve(Instance(0, {}), 0);
  const auto* found = std::get_if<dm::Found>(&result);
  REQUIRE(found != nullptr);
  CHECK(found->matching.empty());
}

TEST_CASE("Solve stops at the choice limit", "[dm]") {
  const auto result = dm::Solve(Small(), 0);
  const auto* reached = std::get_if<dm::LimitReached>(&result);
  REQUIRE(reached != nullptr);
  CHECK(reached->limit == 0);
}

TEST_CASE("Solve rejects an instance that needs 2^32 nodes", "[dm]") {
  const std::uint32_t q = 1'431'655'765;
  const auto result = dm::Solve(Instance(q, {}), 100);
  const auto* large = std::get_if<dm::TooLarge>(&result);
  REQUIRE(large != nullptr);
  CHECK(large->nodes == 1 + 3 * std::uint64_t{q});
  CHECK(large->nodes == std::uint64_t{1} << 32);
}

TEST_CASE("Solve agrees with an exhaustive search", "[dm]") {
  std::mt19937 random(2026);
  for (int round = 0; round < 400; ++round) {
    const std::uint32_t q = 1 + random() % 3;
    const std::size_t count = random() % 9;
    std::vector<Triple> triples;
    for (std::size_t index = 0; index < count; ++index) {
      triples.push_back(T(random() % q, random() % q, random() % q));
    }
    const Instance instance(q, triples);
    CAPTURE(round, q, count);
    const auto result = dm::Solve(instance, 1'000'000);
    REQUIRE_FALSE(std::holds_alternative<dm::LimitReached>(result));
    const auto* found = std::get_if<dm::Found>(&result);
    CHECK((found != nullptr) == HasMatching(instance));
    if (found != nullptr) {
      CHECK(dm::Check(instance, found->matching).has_value());
    }
  }
}

}  // namespace
