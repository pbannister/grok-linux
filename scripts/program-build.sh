#!/bin/sh
#
# program-build.sh: configure and build the linux-engram tool.
#
# Usage: program-build.sh [OUTPUT_DIR] [--debug] [--help]
#
# The default OUTPUT_DIR is dataflow.out/build/ and the default build is
# Release with static linkage. Tests pass their own tests.out/<name>/build/
# directory so build output stays inside the test sandbox.
set -eu

DIRECTORY_SCRIPT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
PROJECT_ROOT=$(CDPATH= cd -- "$DIRECTORY_SCRIPT/.." && pwd)
DIRECTORY_BUILD="$PROJECT_ROOT/dataflow.out/build"
BUILD_TYPE=Release
directory_given=0

usage() {
    echo 'usage: program-build.sh [OUTPUT_DIR] [--debug] [--help]' >&2
    exit 2
}

for argument in "$@"; do
    case "$argument" in
        --debug) BUILD_TYPE=Debug ;;
        -h|--help) usage ;;
        -*) usage ;;
        *)
            [ "$directory_given" -eq 0 ] || usage
            DIRECTORY_BUILD=$argument
            directory_given=1
            ;;
    esac
done

case "$DIRECTORY_BUILD" in
    /*) ;;
    *) DIRECTORY_BUILD="$PROJECT_ROOT/$DIRECTORY_BUILD" ;;
esac

command -v cmake >/dev/null 2>&1 || {
    echo 'program-build: missing required tool: cmake' >&2
    exit 1
}

mkdir -p "$DIRECTORY_BUILD"
cmake -S "$PROJECT_ROOT/sources" -B "$DIRECTORY_BUILD" \
    -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
    -DINTENT_STATIC_LINK=ON >/dev/null
cmake --build "$DIRECTORY_BUILD" --parallel >/dev/null

FILE_BINARY="$DIRECTORY_BUILD/bin/linux-engram"
[ -x "$FILE_BINARY" ] || {
    echo "program-build: build did not produce $FILE_BINARY" >&2
    exit 1
}

if [ "$BUILD_TYPE" = 'Release' ] && command -v ldd >/dev/null 2>&1; then
    output_ldd=$(ldd "$FILE_BINARY" 2>&1 || true)
    case "$output_ldd" in
        *'not a dynamic executable'*) ;;
        *)
            echo "program-build: release binary is not statically linked: $output_ldd" >&2
            exit 1
            ;;
    esac
fi

echo "program-build: built $FILE_BINARY ($BUILD_TYPE)"
exit 0
