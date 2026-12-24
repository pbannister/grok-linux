#!/bin/sh
#
# Secrets-workflow test: template, check, set, permissions, schema refusals,
# and no-value-output behavior.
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
FILE_SECRETS="$DIRECTORY_TEST/secrets.json"

if ! output_build=$(sh "$REPOSITORY_ROOT/scripts/program-build.sh" "$DIRECTORY_BUILD" 2>&1); then
    printf '%s\n' "$output_build" >&2
    fail_test '30-secrets' 'program build failed'
fi

if ! output_template=$("$FILE_BINARY" secrets template --manifest "$FILE_FIXTURE" --output "$FILE_SECRETS" --json); then
    fail_test '30-secrets' "template failed: $output_template"
fi
printf '%s\n' "$output_template" | python3 -c 'import json,sys; d=json.load(sys.stdin); assert d["schema"]=="intent-secrets-report/v1"; assert d["valid"] is True' \
    || fail_test '30-secrets' 'template JSON has the wrong shape'
[ "$(stat -c %a "$FILE_SECRETS")" = 600 ] || fail_test '30-secrets' 'template mode is not 0600'
python3 - "$FILE_SECRETS" <<'PY'
import json, sys
d = json.load(open(sys.argv[1]))
assert d["schema"] == "intent-secrets/v1"
assert d["values"]["github_token"] == ""
PY

if "$FILE_BINARY" secrets template --manifest "$FILE_FIXTURE" --output "$FILE_SECRETS" --json >/dev/null 2>&1; then
    fail_test '30-secrets' 'template overwrote an existing file'
fi

if output_missing=$("$FILE_BINARY" secrets check --manifest "$FILE_FIXTURE" --secrets-file "$FILE_SECRETS" --json 2>&1); then
    fail_test '30-secrets' 'empty required secret was accepted'
fi
printf '%s\n' "$output_missing" | python3 -c 'import json,sys; d=json.load(sys.stdin); assert d["valid"] is False; assert "github_token" in d["missing_required"]' \
    || fail_test '30-secrets' 'missing required secret was not reported'

if ! output_set=$(printf '%s\n' 'fixture-secret-value' | "$FILE_BINARY" secrets set --secrets-file "$FILE_SECRETS" github_token --json); then
    fail_test '30-secrets' "secrets set failed: $output_set"
fi
if printf '%s\n' "$output_set" | grep -qF 'fixture-secret-value'; then
    fail_test '30-secrets' 'secrets set printed the secret value'
fi
[ "$(stat -c %a "$FILE_SECRETS")" = 600 ] || fail_test '30-secrets' 'secrets set changed mode'
grep -qF '"fixture-secret-value"' "$FILE_SECRETS" || fail_test '30-secrets' 'secrets set did not store value'

if ! output_check=$("$FILE_BINARY" secrets check --manifest "$FILE_FIXTURE" --secrets-file "$FILE_SECRETS" --json); then
    fail_test '30-secrets' "filled secrets check failed: $output_check"
fi
printf '%s\n' "$output_check" | python3 -c 'import json,sys; d=json.load(sys.stdin); assert d["valid"] is True; assert "fixture-secret-value" not in json.dumps(d)' \
    || fail_test '30-secrets' 'secrets check output leaked or rejected valid file'

chmod 644 "$FILE_SECRETS"
if "$FILE_BINARY" secrets check --manifest "$FILE_FIXTURE" --secrets-file "$FILE_SECRETS" --json >/dev/null 2>&1; then
    fail_test '30-secrets' 'insecure secrets permissions were accepted'
fi
chmod 600 "$FILE_SECRETS"

printf '%s\n' '{"schema":"intent-secrets/v9","values":{}}' > "$FILE_SECRETS"
chmod 600 "$FILE_SECRETS"
if "$FILE_BINARY" secrets check --manifest "$FILE_FIXTURE" --secrets-file "$FILE_SECRETS" --json >/dev/null 2>&1; then
    fail_test '30-secrets' 'unknown secrets schema was accepted'
fi

test_output_cleanup "$DIRECTORY_TEST"
echo '30-secrets: ok'
exit 0
