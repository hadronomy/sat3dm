dir_path := justfile_directory()
dir_name := file_name(justfile_directory())

# Select a preset on the command line with a command such as
# `just preset=debug test`.
preset := "release"

_default:
    @just --list --unsorted

# Configure the preset if it has no build directory. Then build it.
build *ARGS:
    @test -f build/{{preset}}/build.ninja || cmake --preset {{preset}}
    @cmake --build --preset {{preset}} {{ARGS}}

# Build and run the tests. Pass CTest arguments such as `just test -L domain`.
test *ARGS: build
    @ctest --preset {{preset}} {{ARGS}}

# Build and run sat3dm from the directory in which you run just.
run *ARGS:
    @just preset={{preset}} build -- --quiet
    @cd {{invocation_directory()}} && {{dir_path}}/build/{{preset}}/bin/sat3dm {{ARGS}}

# Check the format, build the release preset, and run the tests.
verify: format-check
    cmake --workflow --preset release

# Check the format, build with sanitizers, and run the tests.
sanitize: format-check
    cmake --workflow --preset sanitize

# Check the format and run the lint workflow.
lint: format-check
    cmake --workflow --preset lint

# Build the API reference in build/docs/html.
docs:
    cmake --preset docs
    cmake --build --preset docs

# Format the C++ files of the project.
format:
    find src include tests -type f \( -name '*.h' -o -name '*.cc' \) -print0 | xargs -0 "${CLANG_FORMAT:-clang-format}" -i

# Find formatting errors without changing the files.
format-check:
    find src include tests -type f \( -name '*.h' -o -name '*.cc' \) -print0 | xargs -0 "${CLANG_FORMAT:-clang-format}" --dry-run --Werror

# Remove the build files of the preset.
clean:
    cmake --build --preset {{preset}} --target clean

# Archive the files that the ignore list permits.
tar:
    cd .. && tar cvfz ./{{dir_name}}/{{dir_name}}.tar.gz --exclude-from={{dir_name}}/.gitignore --exclude=.git {{dir_name}}
