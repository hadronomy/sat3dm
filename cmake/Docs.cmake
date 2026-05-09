# Use the README as the main page and Javadoc-style comments for the API
# reference. Treat warnings as errors to catch invalid parameter names and
# broken references.
find_package(Doxygen 1.9.8 REQUIRED)

# Doxygen runs the filter through a shell. The escaped quotes keep paths with
# spaces whole, so the value must reach the Doxyfile without more quoting.
set(q [[\"]])
set(DOXYGEN_INPUT_FILTER
  "\"${q}${CMAKE_COMMAND}${q} -D HOMEPAGE=${PROJECT_HOMEPAGE_URL} -P ${q}${CMAKE_CURRENT_LIST_DIR}/DoxygenFilter.cmake${q}\""
)
set(DOXYGEN_VERBATIM_VARS DOXYGEN_INPUT_FILTER)

set(DOXYGEN_JAVADOC_AUTOBRIEF YES)
set(DOXYGEN_USE_MDFILE_AS_MAINPAGE "${PROJECT_SOURCE_DIR}/README.md")
set(DOXYGEN_FILE_PATTERNS *.h *.md)
set(DOXYGEN_STRIP_FROM_PATH "${PROJECT_SOURCE_DIR}")
set(DOXYGEN_STRIP_FROM_INC_PATH "${PROJECT_SOURCE_DIR}/include" "${PROJECT_SOURCE_DIR}/src")
set(DOXYGEN_EXTRACT_ANON_NSPACES NO)
set(DOXYGEN_SOURCE_BROWSER YES)
set(DOXYGEN_GENERATE_TREEVIEW YES)
set(DOXYGEN_HTML_COLORSTYLE AUTO_LIGHT)
set(DOXYGEN_USE_MATHJAX YES)
set(DOXYGEN_MATHJAX_VERSION MathJax_3)
set(DOXYGEN_WARN_NO_PARAMDOC YES)
set(DOXYGEN_WARN_AS_ERROR FAIL_ON_WARNINGS)
set(DOXYGEN_QUIET YES)

doxygen_add_docs(docs
  "${PROJECT_SOURCE_DIR}/README.md"
  "${PROJECT_SOURCE_DIR}/include"
  "${PROJECT_SOURCE_DIR}/src"
  ALL
  COMMENT "Build the API reference in ${CMAKE_CURRENT_BINARY_DIR}/html"
)
