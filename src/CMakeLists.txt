# Keep the reduction, DIMACS parsing, and diagnostics in the core library
# so callers can use them independently of the CLI.
add_library(core STATIC)
target_sources(core
  PRIVATE
    diagnostics/diagnostic.cc
    diagnostics/render.cc
    diagnostics/source.cc
    dm/instance.cc
    dm/solve.cc
    reduce/layout.cc
    reduce/reduction.cc
    sat/dimacs.cc
    sat/formula.cc
    terminal/capabilities.cc
  PUBLIC
    FILE_SET HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR}
    FILES
      ${PROJECT_SOURCE_DIR}/include/diagnostics/diagnostic.h
      ${PROJECT_SOURCE_DIR}/include/diagnostics/render.h
      ${PROJECT_SOURCE_DIR}/include/diagnostics/source.h
      ${PROJECT_SOURCE_DIR}/include/dm/instance.h
      ${PROJECT_SOURCE_DIR}/include/dm/solve.h
      ${PROJECT_SOURCE_DIR}/include/reduce/layout.h
      ${PROJECT_SOURCE_DIR}/include/reduce/reduction.h
      ${PROJECT_SOURCE_DIR}/include/sat/dimacs.h
      ${PROJECT_SOURCE_DIR}/include/sat/formula.h
      terminal/capabilities.h
)

# Keep the text of the reduction and matching with the terminal styles.
add_library(presentation STATIC)
target_link_libraries(presentation PUBLIC core)
target_sources(presentation
  PRIVATE
    reduce/render.cc
    terminal/style.cc
  PUBLIC
    FILE_SET HEADERS
    FILES
      reduce/render.h
      terminal/style.h
)

add_library(cli STATIC)
target_link_libraries(cli PUBLIC presentation CLI11::CLI11)
target_compile_definitions(cli
  PRIVATE
    SAT3DM_VERSION="${PROJECT_VERSION}"
    SAT3DM_HOMEPAGE="${PROJECT_HOMEPAGE_URL}"
)
target_sources(cli
  PRIVATE
    cli/app.cc
    cli/explain.cc
    cli/help.cc
    cli/io.cc
    cli/reduce.cc
  PUBLIC
    FILE_SET HEADERS
    FILES
      cli/commands.h
      cli/help.h
      cli/io.h
)

add_executable(sat3dm main.cc)
target_link_libraries(sat3dm PRIVATE cli)

include(GNUInstallDirs)
install(TARGETS sat3dm)
