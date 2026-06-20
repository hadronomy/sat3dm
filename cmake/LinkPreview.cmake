# Adds link preview tags to the head of each page of the API reference:
# a description, Open Graph and Twitter card tags, a canonical URL, a home
# screen icon, and the theme colors. Doxygen has no option for extra head
# tags, so cmake/Docs.cmake runs this script after each build.
#
# Usage: cmake -D HTML=<dir> -D URL=<published URL> -D NAME=<project>
#              -D DESCRIPTION=<text> -P LinkPreview.cmake

function(escape_attribute text out)
  string(REPLACE "\"" "&quot;" text "${text}")
  set(${out} "${text}" PARENT_SCOPE)
endfunction()

# The summary of a class, namespace, or file page is its brief description:
# the first paragraph of the contents, which ends in a "More..." link.
function(brief_of page out)
  set(${out} "" PARENT_SCOPE)
  string(FIND "${page}" "<div class=\"contents\">" start)
  if(start EQUAL -1)
    return()
  endif()
  string(SUBSTRING "${page}" ${start} 4000 head)
  if(NOT head MATCHES "^<div class=\"contents\">[ \n]*<p>")
    return()
  endif()
  string(FIND "${head}" "<a href=\"#details\">" more)
  string(FIND "${head}" "</p>" close)
  if(more EQUAL -1 OR more GREATER close)
    return()
  endif()
  string(FIND "${head}" "<p>" open)
  math(EXPR open "${open} + 3")
  math(EXPR length "${more} - ${open}")
  string(SUBSTRING "${head}" ${open} ${length} brief)
  string(REGEX REPLACE "<[^>]*>" "" brief "${brief}")
  string(REGEX REPLACE "[ \n]+" " " brief "${brief}")
  string(STRIP "${brief}" brief)
  set(${out} "${brief}" PARENT_SCOPE)
endfunction()

escape_attribute("${DESCRIPTION}" site_description)
set(image_alt "The ${NAME} wordmark beside the gadgets of the reduction for a two-clause formula: three variable rings, two clause pairs, and four garbage pairs, with the 12 triples of a matching filled in")

file(GLOB pages "${HTML}/*.html")
foreach(path IN LISTS pages)
  file(READ "${path}" page)
  if(page MATCHES "property=\"og:title\"" OR NOT page MATCHES "<title>([^<]*)</title>")
    continue()
  endif()
  set(full_title "${CMAKE_MATCH_1}")
  get_filename_component(file "${path}" NAME)
  if(file STREQUAL "index.html")
    set(title "${NAME}")
    set(page_url "${URL}")
    set(description "${site_description}")
  else()
    string(REGEX REPLACE "^${NAME}: " "" title "${full_title}")
    set(page_url "${URL}${file}")
    brief_of("${page}" description)
    if(description STREQUAL "")
      set(description "${site_description}")
    else()
      escape_attribute("${description}" description)
    endif()
  endif()
  escape_attribute("${title}" title)
  # Page text holds HTML entities such as &lt;, and their semicolons would
  # split a CMake list, so the tags build up as one string. The theme colors
  # match --paper in docs/theme.css.
  set(tags "")
  foreach(tag
      "<meta name=\"description\" content=\"${description}\"/>"
      "<link rel=\"canonical\" href=\"${page_url}\"/>"
      "<meta property=\"og:type\" content=\"website\"/>"
      "<meta property=\"og:site_name\" content=\"${NAME}\"/>"
      "<meta property=\"og:title\" content=\"${title}\"/>"
      "<meta property=\"og:description\" content=\"${description}\"/>"
      "<meta property=\"og:url\" content=\"${page_url}\"/>"
      "<meta property=\"og:image\" content=\"${URL}social-card.png\"/>"
      "<meta property=\"og:image:type\" content=\"image/png\"/>"
      "<meta property=\"og:image:width\" content=\"1200\"/>"
      "<meta property=\"og:image:height\" content=\"630\"/>"
      "<meta property=\"og:image:alt\" content=\"${image_alt}\"/>"
      "<meta name=\"twitter:card\" content=\"summary_large_image\"/>"
      "<link rel=\"apple-touch-icon\" href=\"touch-icon.png\"/>"
      "<meta name=\"theme-color\" media=\"(prefers-color-scheme: light)\" content=\"#fbfbfb\"/>"
      "<meta name=\"theme-color\" media=\"(prefers-color-scheme: dark)\" content=\"#141414\"/>"
  )
    string(APPEND tags "${tag}\n")
  endforeach()
  string(REPLACE "</title>\n" "</title>\n${tags}" page "${page}")
  file(WRITE "${path}" "${page}")
endforeach()
