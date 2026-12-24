#!/bin/sh
#
# Manifest validation test: builds the tool and checks linux-engram validate on the
# example fixture and malformed variants.
#
# Tier: tool-gated (cmake, C++ compiler, python3).
set -eu

DIRECTORY_SCRIPT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPOSITORY_ROOT=$(CDPATH= cd -- "$DIRECTORY_SCRIPT/.." && pwd)

. "$DIRECTORY_SCRIPT/lib/test_helpers.sh"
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
FILE_FIXTURE="$REPOSITORY_ROOT/dataflow.in/intent-v0-example.json"

if ! output_build=$(sh "$REPOSITORY_ROOT/scripts/program-build.sh" "$DIRECTORY_BUILD" 2>&1); then
    printf '%s\n' "$output_build" >&2
    fail_test '15-manifest-validate' 'program build failed'
fi

if ! output_valid=$("$FILE_BINARY" validate --manifest "$FILE_FIXTURE" --json); then
    fail_test '15-manifest-validate' "example fixture was rejected: $output_valid"
fi
printf '%s\n' "$output_valid" | python3 -c 'import json,sys; d=json.load(sys.stdin); assert d["schema"]=="intent-validate/v1"; assert d["valid"] is True; assert len(d["checksum"])==64' \
    || fail_test '15-manifest-validate' "valid JSON output has the wrong shape"

python3 - "$FILE_FIXTURE" "$DIRECTORY_TEST" <<'PY'
import json
import pathlib
import sys

fixture = pathlib.Path(sys.argv[1])
outdir = pathlib.Path(sys.argv[2])
data = json.loads(fixture.read_text())

def write(name, obj):
    (outdir / name).write_text(json.dumps(obj))

bad = json.loads(json.dumps(data))
bad["schema"] = "intent/v9"
write("bad-schema.json", bad)

bad = json.loads(json.dumps(data))
bad["catalog"] = "intent-catalog/v2"
write("bad-catalog.json", bad)

bad = json.loads(json.dumps(data))
bad["checks"] = []
write("unbacked.json", bad)

bad = json.loads(json.dumps(data))
bad["attestations"].append(dict(data["attestations"][0], id="backup-drill-2"))
write("two-active.json", bad)

bad = json.loads(json.dumps(data))
bad["attestations"][0]["renewed_from"] = bad["attestations"][0]["id"]
write("cycle.json", bad)

bad = json.loads(json.dumps(data))
bad["attestations"] = [bad["attestations"][0]]
bad["attestations"][0]["date"] = "2019-12-20"
bad["attestations"][0]["expires"] = "2020-01-01"
bad["attestations"][0]["id"] = "backup-old"
good = json.loads(json.dumps(data["attestations"][0]))
good["id"] = "backup-renewed"
good["renewed_from"] = "backup-old"
bad["attestations"].append(good)
write("expired-superseded.json", bad)

(outdir / "malformed.json").write_text("{")
PY

if "$FILE_BINARY" validate --manifest "$DIRECTORY_TEST/bad-schema.json" >/dev/null 2>&1; then
    fail_test '15-manifest-validate' 'unknown schema was accepted'
fi
if "$FILE_BINARY" validate --manifest "$DIRECTORY_TEST/bad-catalog.json" >/dev/null 2>&1; then
    fail_test '15-manifest-validate' 'unknown catalog was accepted'
fi
if "$FILE_BINARY" validate --manifest "$DIRECTORY_TEST/unbacked.json" >/dev/null 2>&1; then
    fail_test '15-manifest-validate' 'unbacked constraint was accepted'
fi
if "$FILE_BINARY" validate --manifest "$DIRECTORY_TEST/two-active.json" >/dev/null 2>&1; then
    fail_test '15-manifest-validate' 'multiple active attestations were accepted'
fi
if "$FILE_BINARY" validate --manifest "$DIRECTORY_TEST/cycle.json" >/dev/null 2>&1; then
    fail_test '15-manifest-validate' 'cyclic renewal was accepted'
fi
if ! "$FILE_BINARY" validate --manifest "$DIRECTORY_TEST/expired-superseded.json" >/dev/null 2>&1; then
    fail_test '15-manifest-validate' 'expired superseded attestation was rejected'
fi
if "$FILE_BINARY" validate --manifest "$DIRECTORY_TEST/malformed.json" >/dev/null 2>&1; then
    fail_test '15-manifest-validate' 'malformed JSON was accepted'
fi

FILE_TESTS="$DIRECTORY_BUILD/bin/manifest_tests"
[ -x "$FILE_TESTS" ] || fail_test '15-manifest-validate' 'manifest_tests binary was not built'
if ! output_tests=$("$FILE_TESTS" "$FILE_FIXTURE" 2>&1); then
    printf '%s\n' "$output_tests" >&2
    fail_test '15-manifest-validate' 'manifest_tests failed'
fi

test_output_cleanup "$DIRECTORY_TEST"
echo '15-manifest-validate: ok'
exit 0
