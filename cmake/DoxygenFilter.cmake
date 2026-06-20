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

# Doxygen has no lexer for shell, so the filter marks up each ```bash block
# itself. It gives commands, options, strings, and comments the classes that
# Doxygen gives C++ keywords, types, strings, and comments, so the theme
# colors both the same way. The README keeps to one command per line.
function(highlight_shell code out)
  string(REPLACE "&" "&amp;" code "${code}")
  string(REPLACE "<" "&lt;" code "${code}")
  string(REPLACE ">" "&gt;" code "${code}")
  set(html "")
  while(NOT code STREQUAL "")
    string(FIND "${code}" "\n" end)
    if(end EQUAL -1)
      set(line "${code}")
      set(code "")
    else()
      string(SUBSTRING "${code}" 0 ${end} line)
      math(EXPR end "${end} + 1")
      string(SUBSTRING "${code}" ${end} -1 code)
    endif()
    string(REGEX REPLACE "'([^']*)'" "<span class=\"stringliteral\">'\\1'</span>" line "${line}")
    string(REGEX REPLACE "^([^#]*[ \t])(#.*)$" "\\1<span class=\"comment\">\\2</span>" line "${line}")
    string(REGEX REPLACE " (--?[A-Za-z][A-Za-z0-9_-]*)" " <span class=\"keywordtype\">\\1</span>" line "${line}")
    string(REGEX REPLACE "^(sudo )?([^ ]+)" "\\1<span class=\"keyword\">\\2</span>" line "${line}")
    string(REGEX REPLACE "^sudo " "<span class=\"keyword\">sudo</span> " line "${line}")
    string(APPEND html "<div class=\"line\">${line}</div>\n")
  endwhile()
  set(${out} "@htmlonly[block]\n<div class=\"fragment\">${html}</div>\n@endhtmlonly\n" PARENT_SCOPE)
endfunction()

math(EXPR last "${CMAKE_ARGC} - 1")
set(path "${CMAKE_ARGV${last}}")
file(READ "${path}" text)
if(path MATCHES "\\.md$")
  # The README opens with a header for GitHub: a banner that swaps with the
  # theme through <picture>, badges, and links to GitHub heading anchors.
  # Doxygen supports none of these, so the filter drops the header and gives
  # the page a short title. Without one, the page takes the project name, and
  # the browser tab reads "sat3dm: sat3dm". The sidebar already shows the
  # tagline under the logo.
  if(text MATCHES "^<div align=\"center\">")
    string(FIND "${text}" "</div>\n" end)
    math(EXPR end "${end} + 7")
    string(SUBSTRING "${text}" ${end} -1 text)
    string(REGEX REPLACE "^\n+" "" text "${text}")
    set(text "# Introduction\n\n${text}")
  endif()
  # The images of program output swap with the theme through <picture>.
  # Doxygen rejects the tag, so it passes to the page as raw HTML, with the
  # images that cmake/Docs.cmake copies next to the page.
  string(REGEX REPLACE "(<picture>[^<]*<source [^>]*>[^<]*<img [^>]*>[^<]*</picture>)" "@htmlonly[block]\n\\1\n@endhtmlonly" text "${text}")
  string(REPLACE "\".github/assets/" "\"" text "${text}")
  string(REGEX REPLACE "\\]\\(([^):#]+)\\)" "](${HOMEPAGE}/blob/main/\\1)" text "${text}")
  while(TRUE)
    string(FIND "${text}" "```bash\n" start)
    if(start EQUAL -1)
      break()
    endif()
    string(SUBSTRING "${text}" 0 ${start} head)
    math(EXPR start "${start} + 8")
    string(SUBSTRING "${text}" ${start} -1 rest)
    string(FIND "${rest}" "\n```\n" end)
    string(SUBSTRING "${rest}" 0 ${end} code)
    math(EXPR end "${end} + 5")
    string(SUBSTRING "${rest}" ${end} -1 rest)
    highlight_shell("${code}" html)
    set(text "${head}${html}${rest}")
  endwhile()
endif()
string(REGEX REPLACE "\\$`([^`]*)`\\$" "@f$\\1@f$" text "${text}")
string(REGEX REPLACE "```math\n([^`]*)```" "@f[\n\\1@f]" text "${text}")
# Doxygen reads the filtered text from a pipe, and script mode has no other way
# to write to standard output.
file(WRITE /dev/stdout "${text}")
