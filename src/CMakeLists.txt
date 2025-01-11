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
