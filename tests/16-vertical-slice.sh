#!/bin/sh
#
# Vertical-slice test: M1.5 plan, check, and apply dry-run on Ubuntu and Fedora
# fixtures with fake command shims.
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
DIRECTORY_SHIM="$DIRECTORY_TEST/bin"
FILE_BINARY="$DIRECTORY_BUILD/bin/intent"
FILE_FIXTURE="$REPOSITORY_ROOT/dataflow.in/intent-v0-example.json"
mkdir -p "$DIRECTORY_SHIM"

if ! output_build=$(sh "$REPOSITORY_ROOT/scripts/program-build.sh" "$DIRECTORY_BUILD" 2>&1); then
    printf '%s\n' "$output_build" >&2
    fail_test '16-vertical-slice' 'program build failed'
fi

for tool_name in cc cmake gtk4-demo code nvim freecad orcaslicer; do
    printf '#!/bin/sh\nexit 0\n' > "$DIRECTORY_SHIM/$tool_name"
    chmod 755 "$DIRECTORY_SHIM/$tool_name"
done
for tool_name in dpkg-query rpm; do
    printf '#!/bin/sh\nexit 1\n' > "$DIRECTORY_SHIM/$tool_name"
    chmod 755 "$DIRECTORY_SHIM/$tool_name"
done

for distro_name in ubuntu fedora; do
    if ! output_plan=$(PATH="$DIRECTORY_SHIM:$PATH" "$FILE_BINARY" plan --manifest "$FILE_FIXTURE" --distro "$distro_name" --json); then
        fail_test '16-vertical-slice' "plan failed for $distro_name: $output_plan"
    fi
    printf '%s\n' "$output_plan" | python3 -c 'import json,sys; d=json.load(sys.stdin); assert d["schema"]=="intent-plan/v1"; assert len(d["actions"])==4; assert len(d["gaps"])==0; assert len(d["plan_digest"])==64; assert d["distro"]==sys.argv[1]' "$distro_name" \
        || fail_test '16-vertical-slice' "plan output has the wrong shape for $distro_name"
done

if ! output_check=$(PATH="$DIRECTORY_SHIM:$PATH" "$FILE_BINARY" check --manifest "$FILE_FIXTURE" --json); then
    fail_test '16-vertical-slice' "check failed: $output_check"
fi
printf '%s\n' "$output_check" | python3 -c 'import json,sys; d=json.load(sys.stdin); assert d["schema"]=="intent-check/v1"; assert d["status"]=="PASS"; assert all(r["status"]=="PASS" for r in d["results"])' \
    || fail_test '16-vertical-slice' 'check output has the wrong shape'

if ! output_dry=$(PATH="$DIRECTORY_SHIM:$PATH" "$FILE_BINARY" apply --manifest "$FILE_FIXTURE" --distro ubuntu --dry-run --json); then
    fail_test '16-vertical-slice' "apply dry-run failed: $output_dry"
fi
printf '%s\n' "$output_dry" | python3 -c 'import json,sys; d=json.load(sys.stdin); assert d["schema"]=="intent-report/v1"; assert d["mode"]=="dry-run"; assert len(d["actions"])==4; assert len(d["plan_digest"])==64' \
    || fail_test '16-vertical-slice' 'dry-run output has the wrong shape'

FILE_TESTS="$DIRECTORY_BUILD/bin/vertical_slice_tests"
[ -x "$FILE_TESTS" ] || fail_test '16-vertical-slice' 'vertical_slice_tests binary was not built'
if ! output_tests=$(PATH="$DIRECTORY_SHIM:$PATH" "$FILE_TESTS" "$FILE_FIXTURE" 2>&1); then
    printf '%s\n' "$output_tests" >&2
    fail_test '16-vertical-slice' 'vertical_slice_tests failed'
fi

test_output_cleanup "$DIRECTORY_TEST"
echo '16-vertical-slice: ok'
exit 0
