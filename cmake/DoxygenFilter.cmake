# Doxygen input filter: cmake -D HOMEPAGE=<url> -P DoxygenFilter.cmake <file>
#
# The README and the doc comments write math the way GitHub does, as $`...`$
# inline and in ```math blocks. GitHub renders that form, and editor hovers
# show it as code. Doxygen reads neither form, so this filter rewrites each
# formula as @f$...@f$ or @f[...@f] before Doxygen parses the file. Neither
# pattern can match a shell prompt or a plain code span, so the rewrite needs
# no Markdown parser.
#
# Relative links in Markdown files name files in the repository, which the HTML
# output does not hold, so the filter points them at HOMEPAGE.
math(EXPR last "${CMAKE_ARGC} - 1")
set(path "${CMAKE_ARGV${last}}")
file(READ "${path}" text)
string(REGEX REPLACE "\\$`([^`]*)`\\$" "@f$\\1@f$" text "${text}")
string(REGEX REPLACE "```math\n([^`]*)```" "@f[\n\\1@f]" text "${text}")
if(path MATCHES "\\.md$")
  string(REGEX REPLACE "\\]\\(([^):#]+)\\)" "](${HOMEPAGE}/blob/main/\\1)" text "${text}")
endif()
# Doxygen reads the filtered text from a pipe, and script mode has no other way
# to write to standard output.
file(WRITE /dev/stdout "${text}")
