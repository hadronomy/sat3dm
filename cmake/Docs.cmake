# Use the README as the main page and Javadoc-style comments for the API
# reference. Treat warnings as errors to catch invalid parameter names and
# broken references.
find_package(Doxygen 1.9.8 REQUIRED)

# Doxygen Awesome replaces the default stylesheet, and docs/theme.css sets its
# variables to the palette of the README banner.
include(FetchContent)
FetchContent_Declare(
  doxygen-awesome-css
  URL https://github.com/jothepro/doxygen-awesome-css/archive/refs/tags/v2.4.2.tar.gz
  URL_HASH SHA256=6f527e5733723bfd7243c28f24588dca4714cf977fea6147fdb4ae2050244409
)
FetchContent_MakeAvailable(doxygen-awesome-css)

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
# Graphviz is optional, so leave its graphs out and get the same reference on
# every machine.
set(DOXYGEN_HAVE_DOT NO)
set(DOXYGEN_GENERATE_TREEVIEW YES)
# Keep in sync with --side-nav-fixed-width in docs/theme.css.
set(DOXYGEN_TREEVIEW_WIDTH 300)
set(DOXYGEN_DISABLE_INDEX NO)
set(DOXYGEN_FULL_SIDEBAR NO)
set(DOXYGEN_HTML_COLORSTYLE LIGHT)
set(DOXYGEN_HTML_EXTRA_STYLESHEET
  "${doxygen-awesome-css_SOURCE_DIR}/doxygen-awesome.css"
  "${doxygen-awesome-css_SOURCE_DIR}/doxygen-awesome-sidebar-only.css"
  "${PROJECT_SOURCE_DIR}/docs/theme.css"
)
# Doxygen 1.11 added the tab icon. Earlier versions warn about the tag, which
# fails a build that treats warnings as errors.
if(DOXYGEN_VERSION VERSION_GREATER_EQUAL 1.11)
  set(DOXYGEN_PROJECT_ICON "${PROJECT_SOURCE_DIR}/docs/icon.svg")
endif()
set(DOXYGEN_PROJECT_LOGO "${PROJECT_SOURCE_DIR}/docs/logo.svg")
# The README shows program output as images. DoxygenFilter.cmake points the
# main page at these copies. Link previews use the social card, a PNG made
# from its SVG with: rsvg-convert -w 1200 -h 630 docs/social-card.svg
file(GLOB output_images "${PROJECT_SOURCE_DIR}/.github/assets/output-*.svg")
set(DOXYGEN_HTML_EXTRA_FILES
  ${output_images}
  "${PROJECT_SOURCE_DIR}/docs/social-card.png"
  "${PROJECT_SOURCE_DIR}/docs/touch-icon.png"
)
set(DOXYGEN_USE_MATHJAX YES)
set(DOXYGEN_MATHJAX_VERSION MathJax_3)
# SVG output needs no web fonts, so a formula appears once, without a blank
# gap while fonts load.
set(DOXYGEN_MATHJAX_FORMAT SVG)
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

# Link previews need absolute URLs, so the pages name the published copy.
set(SAT3DM_DOCS_URL "https://hadronomy.github.io/sat3dm/"
  CACHE STRING "Where GitHub Pages publishes the API reference, with a final slash"
)
add_custom_command(TARGET docs POST_BUILD
  COMMAND "${CMAKE_COMMAND}"
    -D "HTML=${CMAKE_CURRENT_BINARY_DIR}/html"
    -D "URL=${SAT3DM_DOCS_URL}"
    -D "NAME=${PROJECT_NAME}"
    -D "DESCRIPTION=${PROJECT_DESCRIPTION}"
    -P "${CMAKE_CURRENT_LIST_DIR}/LinkPreview.cmake"
  VERBATIM
)
