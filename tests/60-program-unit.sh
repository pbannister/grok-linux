#!/bin/sh
#
# Program unit-test wrapper: tool-gated C++ build and unit tests.
#
# Builds the intent tool and util_tests inside this test's own tests.out/
# working directory, runs the unit tests, and cleans up on success. Skips with
# the standard message when CMake or a C++ compiler is absent.
#
# Tier: tool-gated.
set -eu

DIRECTORY_SCRIPT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPOSITORY_ROOT=$(CDPATH= cd -- "$DIRECTORY_SCRIPT/.." && pwd)

. "$DIRECTORY_SCRIPT/lib/test_helpers.sh"
skip_unless_tool cmake
if ! command -v c++ >/dev/null 2>&1 \
        && ! command -v g++ >/dev/null 2>&1 \
        && ! command -v clang++ >/dev/null 2>&1; then
    skip_test 'missing tool: c++'
fi

DIRECTORY_TEST=$(test_output_directory)
DIRECTORY_BUILD="$DIRECTORY_TEST/build"

if ! output_build=$(sh "$REPOSITORY_ROOT/scripts/program-build.sh" "$DIRECTORY_BUILD" 2>&1); then
    printf '%s\n' "$output_build" >&2
    fail_test '60-program-unit' 'program build failed'
fi

FILE_BINARY="$DIRECTORY_BUILD/bin/linux-engram"
[ -x "$FILE_BINARY" ] || fail_test '60-program-unit' 'linux-engram binary was not built'
output_version=$("$FILE_BINARY" --version)
case "$output_version" in
    linux-engram\ *) ;;
    *) fail_test '60-program-unit' "unexpected version output: $output_version" ;;
esac

FILE_TESTS="$DIRECTORY_BUILD/bin/util_tests"
[ -x "$FILE_TESTS" ] || fail_test '60-program-unit' 'util_tests binary was not built'
(
    cd "$DIRECTORY_TEST"
    "$FILE_TESTS"
) || fail_test '60-program-unit' 'util_tests failed'

test_output_cleanup "$DIRECTORY_TEST"
echo '60-program-unit: ok'
exit 0
