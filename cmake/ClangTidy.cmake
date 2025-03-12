# Search the compiler directory for clang-tidy to find a tool from the same
# LLVM release when it is available.
file(REAL_PATH "${CMAKE_CXX_COMPILER}" compiler)
cmake_path(GET compiler PARENT_PATH compiler_bin)
find_program(SAT3DM_CLANG_TIDY_PROGRAM
  NAMES clang-tidy
  HINTS "${compiler_bin}" /opt/homebrew/opt/llvm/bin /usr/local/opt/llvm/bin
  REQUIRED
)
set(CMAKE_CXX_CLANG_TIDY "${SAT3DM_CLANG_TIDY_PROGRAM}" --warnings-as-errors=*)
