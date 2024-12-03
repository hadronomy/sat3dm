add_library(core STATIC)
target_sources(core
  PRIVATE
    sat/formula.cc
  PUBLIC
    FILE_SET HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR}
    FILES
      ${PROJECT_SOURCE_DIR}/include/sat/formula.h
)
