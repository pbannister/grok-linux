#!/bin/sh
#
# program-release.sh: build and stage the static linux-engram binary with a checksum
# sidecar for USB or offline transfer.
#
# Usage: program-release.sh [OUTPUT_DIR]
#
# Defaults:
#   DIRECTORY_BUILD    dataflow.out/build
#   DIRECTORY_RELEASE  dataflow.out/release (or OUTPUT_DIR)
#
# Output:
#   linux-engram        the static binary
#   linux-engram.sha256 only the lowercase SHA-256 digest plus one newline
set -eu

DIRECTORY_SCRIPT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPOSITORY_ROOT=$(CDPATH= cd -- "$DIRECTORY_SCRIPT/.." && pwd)
DIRECTORY_BUILD=${DIRECTORY_BUILD:-"$REPOSITORY_ROOT/dataflow.out/build"}
DIRECTORY_RELEASE=${1:-${DIRECTORY_RELEASE:-"$REPOSITORY_ROOT/dataflow.out/release"}}

fail() {
    echo "program-release: $1" >&2
    exit 1
}

sh "$DIRECTORY_SCRIPT/program-build.sh" "$DIRECTORY_BUILD" >/dev/null \
    || fail 'program build failed'

FILE_BINARY="$DIRECTORY_BUILD/bin/linux-engram"
[ -x "$FILE_BINARY" ] || fail 'program build did not produce linux-engram'

if command -v ldd >/dev/null 2>&1; then
    output_ldd=$(ldd "$FILE_BINARY" 2>&1 || true)
    case "$output_ldd" in
        *'not a dynamic executable'*) ;;
        *) fail "release binary is not statically linked: $output_ldd" ;;
    esac
fi

if command -v sha256sum >/dev/null 2>&1; then
    digest_binary=$(sha256sum "$FILE_BINARY" | cut -d' ' -f1)
elif command -v shasum >/dev/null 2>&1; then
    digest_binary=$(shasum -a 256 "$FILE_BINARY" | cut -d' ' -f1)
else
    fail 'no sha256sum or shasum available'
fi

mkdir -p "$DIRECTORY_RELEASE"
cp "$FILE_BINARY" "$DIRECTORY_RELEASE/linux-engram"
chmod 755 "$DIRECTORY_RELEASE/linux-engram"
printf '%s\n' "$digest_binary" > "$DIRECTORY_RELEASE/linux-engram.sha256"
chmod 644 "$DIRECTORY_RELEASE/linux-engram.sha256"

echo "program-release: $DIRECTORY_RELEASE/linux-engram"
echo "program-release: $DIRECTORY_RELEASE/linux-engram.sha256"
exit 0
