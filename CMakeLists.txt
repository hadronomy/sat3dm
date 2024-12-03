cmake_minimum_required(VERSION 3.28...3.31)

project(
  sat3dm
  VERSION 0.1.0
  DESCRIPTION "Reduce 3SAT to three-dimensional matching, and solve the result"
  HOMEPAGE_URL "https://github.com/hadronomy/sat3dm"
  LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
# Skip module dependency scanning because the project uses headers only.
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/bin")

include(cmake/CheckCompiler.cmake)

add_compile_options(
  -Wall
  -Wextra
  -Wpedantic
  $<$<CXX_COMPILER_ID:Clang,AppleClang>:-Wdocumentation>
)

add_subdirectory(src)
