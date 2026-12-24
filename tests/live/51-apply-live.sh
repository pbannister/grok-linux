#!/bin/sh
#
# Live-state apply/check read-only check: runs check and apply --dry-run against
# the current host using a minimal generated manifest. This script is outside
# the tests/*.sh glob so make test never reads the live host.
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
FILE_MANIFEST="$DIRECTORY_TEST/live-manifest.json"
FILE_SECRETS="$DIRECTORY_TEST/secrets.json"

if ! output_build=$(sh "$PROJECT_ROOT/scripts/program-build.sh" "$DIRECTORY_BUILD" 2>&1); then
    printf '%s\n' "$output_build" >&2
    fail_test '51-apply-live' 'program build failed'
fi

python3 - "$FILE_MANIFEST" "$FILE_SECRETS" <<'PY'
import json
import sys
manifest = {
    "schema": "intent/v0",
    "catalog": "intent-catalog/v1",
    "rule_catalog": "intent-rules/v1",
    "host": "live-check-host",
    "approved_on": "2026-12-23",
    "intents": [{
        "id": "development-workstation",
        "aliases": ["INTENT-01"],
        "title": "Development",
        "required": True,
        "abilities": [{
            "id": "build-c-cpp",
            "checks": [{"type": "binary-present", "name": "sh"}]
        }],
        "preferences": {}
    }],
    "constraints": {},
    "attestations": [],
    "secrets": [],
    "data": {"backups": []},
    "checks": []
}
open(sys.argv[1], "w").write(json.dumps(manifest))
open(sys.argv[2], "w").write(json.dumps({"schema": "intent-secrets/v1", "values": {}}))
PY
chmod 600 "$FILE_SECRETS"

if ! output_check=$("$FILE_BINARY" check --manifest "$FILE_MANIFEST" --json); then
    fail_test '51-apply-live' "live check failed: $output_check"
fi
printf '%s\n' "$output_check" | python3 -c 'import json,sys; d=json.load(sys.stdin); assert d["schema"]=="intent-check/v1"; assert d["status"]=="PASS"' \
    || fail_test '51-apply-live' 'live check output has the wrong shape'

if ! output_dry=$("$FILE_BINARY" apply --manifest "$FILE_MANIFEST" --dry-run --json); then
    fail_test '51-apply-live' "live dry-run failed: $output_dry"
fi
printf '%s\n' "$output_dry" | python3 -c 'import json,sys; d=json.load(sys.stdin); assert d["schema"]=="intent-report/v1"; assert d["mode"]=="dry-run"' \
    || fail_test '51-apply-live' 'live dry-run output has the wrong shape'

test_output_cleanup "$DIRECTORY_TEST"
echo '51-apply-live: ok'
exit 0
