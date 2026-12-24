#!/bin/sh
#
# Bootstrap test: release sidecar creation, static-binary verification,
# isolated-environment execution without interpreters, and checksum-verified
# install/refusal behavior.
#
# Tier: tool-gated (cmake, C++ compiler, sha256sum or shasum).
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
if ! command -v sha256sum >/dev/null 2>&1 && ! command -v shasum >/dev/null 2>&1; then
    skip_test 'missing tool: sha256sum'
fi

DIRECTORY_TEST=$(test_output_directory)
DIRECTORY_BUILD="$DIRECTORY_TEST/build"
DIRECTORY_RELEASE="$DIRECTORY_TEST/release"
DIRECTORY_PREFIX="$DIRECTORY_TEST/prefix"
FILE_RELEASE="$DIRECTORY_RELEASE/linux-engram"
FILE_SHA="$DIRECTORY_RELEASE/linux-engram.sha256"

if ! output_release=$(DIRECTORY_BUILD="$DIRECTORY_BUILD" DIRECTORY_RELEASE="$DIRECTORY_RELEASE" sh "$REPOSITORY_ROOT/scripts/program-release.sh" 2>&1); then
    printf '%s\n' "$output_release" >&2
    fail_test '63-program-bootstrap' 'release build failed'
fi
[ -x "$FILE_RELEASE" ] || fail_test '63-program-bootstrap' 'release binary missing'
[ -f "$FILE_SHA" ] || fail_test '63-program-bootstrap' 'release checksum missing'
python3_check=$(wc -c < "$FILE_SHA" | tr -d ' ')
[ "$python3_check" = 65 ] || fail_test '63-program-bootstrap' 'sidecar is not 64 hex digits plus newline'
if ! printf '%s\n' "$(head -c 64 "$FILE_SHA")" | grep -Eq '^[0-9a-f]{64}$'; then
    fail_test '63-program-bootstrap' 'sidecar is not lowercase hex'
fi
if ! output_version=$(env -i PATH=/usr/bin:/bin "$FILE_RELEASE" --version); then
    fail_test '63-program-bootstrap' "minimal environment execution failed: $output_version"
fi
case "$output_version" in
    linux-engram\ *) ;;
    *) fail_test '63-program-bootstrap' "unexpected minimal version output: $output_version" ;;
esac
if command -v ldd >/dev/null 2>&1; then
    output_ldd=$(ldd "$FILE_RELEASE" 2>&1 || true)
    case "$output_ldd" in
        *'not a dynamic executable'*) ;;
        *) fail_test '63-program-bootstrap' "release binary is dynamic: $output_ldd" ;;
    esac
fi

if ! PREFIX="$DIRECTORY_PREFIX" sh "$REPOSITORY_ROOT/scripts/program-install.sh" "$FILE_RELEASE" "$FILE_SHA" >/dev/null; then
    fail_test '63-program-bootstrap' 'install failed'
fi
[ -x "$DIRECTORY_PREFIX/bin/linux-engram" ] || fail_test '63-program-bootstrap' 'installed binary missing'
env -i PATH=/usr/bin:/bin "$DIRECTORY_PREFIX/bin/linux-engram" --version >/dev/null \
    || fail_test '63-program-bootstrap' 'installed binary failed in minimal environment'

DIRECTORY_TAMPER="$DIRECTORY_TEST/tamper"
mkdir -p "$DIRECTORY_TAMPER"
cp "$FILE_RELEASE" "$DIRECTORY_TAMPER/linux-engram"
cp "$FILE_SHA" "$DIRECTORY_TAMPER/linux-engram.sha256"
printf 'x' >> "$DIRECTORY_TAMPER/linux-engram"
if PREFIX="$DIRECTORY_TEST/prefix-tamper" sh "$REPOSITORY_ROOT/scripts/program-install.sh" "$DIRECTORY_TAMPER/linux-engram" "$DIRECTORY_TAMPER/linux-engram.sha256" >/dev/null 2>&1; then
    fail_test '63-program-bootstrap' 'tampered binary was installed'
fi

DIRECTORY_NOSUM="$DIRECTORY_TEST/nosum"
mkdir -p "$DIRECTORY_NOSUM"
cp "$FILE_RELEASE" "$DIRECTORY_NOSUM/linux-engram"
if PREFIX="$DIRECTORY_TEST/prefix-nosum" sh "$REPOSITORY_ROOT/scripts/program-install.sh" "$DIRECTORY_NOSUM/linux-engram" "$DIRECTORY_NOSUM/linux-engram.sha256" >/dev/null 2>&1; then
    fail_test '63-program-bootstrap' 'binary without checksum was installed'
fi

printf '%s\n' 'not-a-valid-checksum' > "$DIRECTORY_NOSUM/linux-engram.sha256"
if PREFIX="$DIRECTORY_TEST/prefix-bad" sh "$REPOSITORY_ROOT/scripts/program-install.sh" "$DIRECTORY_NOSUM/linux-engram" "$DIRECTORY_NOSUM/linux-engram.sha256" >/dev/null 2>&1; then
    fail_test '63-program-bootstrap' 'binary with malformed checksum was installed'
fi

test_output_cleanup "$DIRECTORY_TEST"
echo '63-program-bootstrap: ok'
exit 0
