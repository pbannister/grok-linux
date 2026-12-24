#!/bin/sh
#
# Live-state bootstrap check: stages a static release and verifies it runs
# under an empty environment with only /usr/bin:/bin on PATH. This script is
# outside tests/*.sh so make test never depends on host binaries.
#
# Tier: live-state.
set -eu

DIRECTORY_SCRIPT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
DIRECTORY_REPOSITORY=$(CDPATH= cd -- "$DIRECTORY_SCRIPT/../.." && pwd)

. "$DIRECTORY_REPOSITORY/common.in/tests/lib/test_helpers.sh"
PROJECT_ROOT="$DIRECTORY_REPOSITORY"
export PROJECT_ROOT
. "$PROJECT_ROOT/tests/lib/project_helpers.sh"
skip_unless_tool cmake
if ! command -v c++ >/dev/null 2>&1 \
        && ! command -v g++ >/dev/null 2>&1 \
        && ! command -v clang++ >/dev/null 2>&1; then
    skip_test 'missing tool: c++'
fi

DIRECTORY_TEST=$(test_output_directory)
DIRECTORY_BUILD="$DIRECTORY_TEST/build"
DIRECTORY_RELEASE="$DIRECTORY_TEST/release"
if ! output_release=$(DIRECTORY_BUILD="$DIRECTORY_BUILD" DIRECTORY_RELEASE="$DIRECTORY_RELEASE" sh "$PROJECT_ROOT/scripts/program-release.sh" 2>&1); then
    printf '%s\n' "$output_release" >&2
    fail_test '52-program-bootstrap-live' 'release build failed'
fi
if ! output_version=$(env -i PATH=/usr/bin:/bin "$DIRECTORY_RELEASE/linux-engram" --version); then
    fail_test '52-program-bootstrap-live' 'release binary failed in minimal environment'
fi
case "$output_version" in
    linux-engram\ *) ;;
    *) fail_test '52-program-bootstrap-live' "unexpected version output: $output_version" ;;
esac
test_output_cleanup "$DIRECTORY_TEST"
echo '52-program-bootstrap-live: ok'
exit 0
