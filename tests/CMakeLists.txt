include(Catch)

# CTest registers each Catch2 test case under its suite label.
# Use `ctest -L domain` to run a suite. Use `ctest -R <name>` to match names.
function(sat3dm_add_test_suite name)
  cmake_parse_arguments(PARSE_ARGV 1 suite "" "" "SOURCES;LIBRARIES")
  add_executable(${name}_tests ${suite_SOURCES})
  target_link_libraries(${name}_tests PRIVATE ${suite_LIBRARIES} Catch2::Catch2WithMain)
  catch_discover_tests(${name}_tests PROPERTIES LABELS ${name})
endfunction()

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
