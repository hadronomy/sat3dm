cmake_minimum_required(VERSION 3.28...3.31)

project(
  sat3dm
  VERSION 0.1.0
  DESCRIPTION "Reduce 3SAT to three-dimensional matching, and solve the result"
  HOMEPAGE_URL "https://github.com/hadronomy/sat3dm"
  LANGUAGES CXX
)

option(BUILD_TESTING "Build the tests" ON)

# Use C++23 for the dependencies too. Catch2 defines its printers for
# std::string_view only when CMake builds it with C++17 or later.
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
# Skip module dependency scanning because the project uses headers only.
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/bin")

include(cmake/CheckCompiler.cmake)

include(cmake/Dependencies.cmake)

# Set directory options here so that they apply only to project targets.
# The separate header checks do not inherit private library options.
add_compile_options(
  -Wall
  -Wextra
  -Wpedantic
  $<$<CXX_COMPILER_ID:Clang,AppleClang>:-Wdocumentation>
)

add_subdirectory(src)

if(BUILD_TESTING)
  enable_testing()
  add_subdirectory(tests)
endif()
