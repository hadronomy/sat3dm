# Use release archives with fixed hashes so that builds use the same
# sources. To use another source, such as system packages, register a
# dependency provider through CMAKE_PROJECT_TOP_LEVEL_INCLUDES.
include(FetchContent)

FetchContent_Declare(
  CLI11
  URL https://github.com/CLIUtils/CLI11/archive/refs/tags/v2.5.0.tar.gz
  URL_HASH SHA256=17e02b4cddc2fa348e5dbdbb582c59a3486fa2b2433e70a0c3bacb871334fd55
  SYSTEM
  EXCLUDE_FROM_ALL
)
FetchContent_MakeAvailable(CLI11)

if(BUILD_TESTING)
  # Enable C here because only the CLI tests need reproc.
  enable_language(C)
  FetchContent_Declare(
    Catch2
    URL https://github.com/catchorg/Catch2/archive/refs/tags/v3.7.1.tar.gz
    URL_HASH SHA256=c991b247a1a0d7bb9c39aa35faf0fe9e19764213f28ffba3109388e62ee0269c
    SYSTEM
    EXCLUDE_FROM_ALL
  )
  set(REPROC++ ON)
  set(REPROC_INSTALL OFF)
  FetchContent_Declare(
    reproc
    URL https://github.com/DaanDeMeyer/reproc/archive/refs/tags/v14.2.5.tar.gz
    URL_HASH SHA256=69467be0cfc80734b821c54ada263c8f1439f964314063f76b7cf256c3dc7ee8
    SYSTEM
    EXCLUDE_FROM_ALL
  )
  FetchContent_MakeAvailable(Catch2 reproc)
  list(APPEND CMAKE_MODULE_PATH "${catch2_SOURCE_DIR}/extras")
endif()
