# Test the compiler and standard library at configuration time. If either
# lacks a required C++23 feature, report it before the build starts.
include(CheckCXXSourceCompiles)

set(CMAKE_REQUIRED_QUIET ON)
check_cxx_source_compiles([[
  #include <algorithm>
  #include <expected>
  #include <print>
  #include <ranges>
  #include <utility>
  #include <vector>

  enum class Index : int {};

  struct Grid {
    int operator[](int row, int column) const { return row + column; }
  };

  int main() {
    const std::vector<int> values{1, 2, 3};
    const auto doubled = values
        | std::views::transform([](int value) { return 2 * value; })
        | std::ranges::to<std::vector>();
    for (const auto [value, twice] : std::views::zip(values, doubled)) {
      std::println("{} {}", value, twice);
    }
    const std::expected<int, Index> result = Grid{}[1, 2];
    return std::ranges::contains(doubled, *result + 1)
        ? std::to_underlying(Index{0}) : 1;
  }
]] SAT3DM_HAS_CXX23)
unset(CMAKE_REQUIRED_QUIET)

if(NOT SAT3DM_HAS_CXX23)
  message(FATAL_ERROR
    "${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION} lacks C++23 "
    "features that sat3dm uses, such as std::print, std::ranges::to, and "
    "std::views::zip.\n"
    "These compilers work: GCC 14 or later, Clang 19 or later, and Apple Clang "
    "17 or later (Xcode 16.3 or later). To use one of them, configure again, "
    "for example:\n"
    "  cmake --preset release --fresh -DCMAKE_CXX_COMPILER=g++-14"
  )
endif()
