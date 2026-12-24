#!/bin/sh
#
# Live-state discovery check: runs read-only discovery against the current
# host and verifies the sanitized proposal. This script is intentionally
# outside the tests/*.sh glob so make test never reads the live host.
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
skip_unless_tool python3
if ! command -v c++ >/dev/null 2>&1 \
        && ! command -v g++ >/dev/null 2>&1 \
        && ! command -v clang++ >/dev/null 2>&1; then
    skip_test 'missing tool: c++'
fi

DIRECTORY_TEST=$(test_output_directory)
DIRECTORY_BUILD="$DIRECTORY_TEST/build"
FILE_BINARY="$DIRECTORY_BUILD/bin/linux-engram"

if ! output_build=$(sh "$PROJECT_ROOT/scripts/program-build.sh" "$DIRECTORY_BUILD" 2>&1); then
    printf '%s\n' "$output_build" >&2
    fail_test '50-discovery-live' 'program build failed'
fi

if ! output_discover=$("$FILE_BINARY" discover --format json); then
    fail_test '50-discovery-live' "current-host discovery failed: $output_discover"
fi
printf '%s\n' "$output_discover" | python3 -c '
import json, re, sys
d = json.load(sys.stdin)
assert d["schema"] == "intent-discover/v1"
assert "rule_catalog" in d
text = json.dumps(d)
assert "preston" not in text
assert not re.search(r"/home/[A-Za-z]", text)
' || fail_test '50-discovery-live' 'current-host discovery proposal has the wrong shape or leaks data'

test_output_cleanup "$DIRECTORY_TEST"
echo '50-discovery-live: ok'
exit 0
