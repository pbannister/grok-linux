#!/bin/sh
#
# program-install.sh: install the static linux-engram binary after checksum
# verification. Never prompts and never reads standard input.
#
# Usage: program-install.sh [BINARY] [CHECKSUM_FILE]
#
# Environment:
#   PREFIX   install prefix (default: $HOME/.local)
#
# The checksum sidecar must contain only the 64 lowercase SHA-256 hex digits
# followed by one newline.
set -eu

PREFIX=${PREFIX:-$HOME/.local}

usage() {
    echo 'usage: program-install.sh [BINARY] [CHECKSUM_FILE]' >&2
    exit 2
}

fail() {
    echo "program-install: $1" >&2
    exit 1
}

case "$#" in
    0|1|2) ;;
    *) usage ;;
esac

FILE_BINARY=${1:-dataflow.out/build/bin/linux-engram}
FILE_CHECKSUM=${2:-"$FILE_BINARY.sha256"}
[ -f "$FILE_BINARY" ] || fail "binary not found: $FILE_BINARY"
[ -f "$FILE_CHECKSUM" ] || fail "checksum sidecar not found: $FILE_CHECKSUM"

if command -v sha256sum >/dev/null 2>&1; then
    digest_binary=$(sha256sum "$FILE_BINARY" | cut -d' ' -f1)
elif command -v shasum >/dev/null 2>&1; then
    digest_binary=$(shasum -a 256 "$FILE_BINARY" | cut -d' ' -f1)
else
    fail 'no sha256sum or shasum available'
fi

checksum_size=$(wc -c < "$FILE_CHECKSUM" | tr -d ' ')
[ "$checksum_size" = 65 ] || fail 'checksum sidecar must be 64 hex digits plus one newline'
checksum_expected=$(head -c 64 "$FILE_CHECKSUM")
if ! printf '%s\n' "$checksum_expected" | grep -Eq '^[0-9a-f]{64}$'; then
    fail 'checksum sidecar is not 64 lowercase hexadecimal digits'
fi
last_byte=$(tail -c 1 "$FILE_CHECKSUM" | od -An -t u1 | tr -d ' ')
[ "$last_byte" = 10 ] || fail 'checksum sidecar must end with one newline'
[ "$checksum_expected" = "$digest_binary" ] \
    || fail "binary checksum mismatch: expected $checksum_expected, got $digest_binary"

if command -v ldd >/dev/null 2>&1; then
    output_ldd=$(ldd "$FILE_BINARY" 2>&1 || true)
    case "$output_ldd" in
        *'not a dynamic executable'*) ;;
        *) fail "binary is not statically linked: $output_ldd" ;;
    esac
fi

mkdir -p "$PREFIX/bin"
FILE_TARGET="$PREFIX/bin/linux-engram"
FILE_TEMP="$FILE_TARGET.installing.$$"
cp "$FILE_BINARY" "$FILE_TEMP"
chmod 755 "$FILE_TEMP"
mv -f "$FILE_TEMP" "$FILE_TARGET"

if ! "$FILE_TARGET" --version >/dev/null 2>&1; then
    fail 'installed binary failed to run --version'
fi

echo "program-install: installed $FILE_TARGET"
exit 0
