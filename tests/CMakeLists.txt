include(Catch)

# CTest registers each Catch2 test case under its suite label.
# Use `ctest -L domain` to run a suite. Use `ctest -R <name>` to match names.
function(sat3dm_add_test_suite name)
  cmake_parse_arguments(PARSE_ARGV 1 suite "" "" "SOURCES;LIBRARIES")
  add_executable(${name}_tests ${suite_SOURCES})
  target_link_libraries(${name}_tests PRIVATE ${suite_LIBRARIES} Catch2::Catch2WithMain)
  catch_discover_tests(${name}_tests PROPERTIES LABELS ${name})
endfunction()

# Supply the paths at compile time. Catch2 test discovery cannot resolve
# references to other targets in environment properties.
add_library(test_support STATIC)
target_link_libraries(test_support PRIVATE reproc++)
target_compile_definitions(test_support
  PRIVATE
    SAT3DM_SOURCE_ROOT="${PROJECT_SOURCE_DIR}"
    SAT3DM_BINARY="$<TARGET_FILE:sat3dm>"
)
target_sources(test_support
  PRIVATE
    support/cli.cc
    support/files.cc
  PUBLIC
    FILE_SET HEADERS
    FILES
      support/cli.h
      support/files.h
)

sat3dm_add_test_suite(domain
  SOURCES
    dm_tests.cc
    reduce_tests.cc
    sat_tests.cc
  LIBRARIES core
)

sat3dm_add_test_suite(presentation
  SOURCES presentation_tests.cc
  LIBRARIES presentation
)

sat3dm_add_test_suite(verification
  SOURCES
    cli_tests.cc
    source_layout_tests.cc
  LIBRARIES test_support
)
add_dependencies(verification_tests sat3dm)
