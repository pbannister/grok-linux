#!/bin/sh
#
# Secret file-template test: secret references resolve only for secret-bearing
# actions, preserve 0600 mode, and never leak values in output or reports.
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
DIRECTORY_ROOT="$DIRECTORY_TEST/root"
FILE_BINARY="$DIRECTORY_BUILD/bin/linux-engram"
FILE_FIXTURE="$REPOSITORY_ROOT/dataflow.in/intent-v0-example.json"
FILE_CATALOG_SOURCE="$REPOSITORY_ROOT/sources/data/provider_catalog.json"
FILE_SECRETS="$DIRECTORY_TEST/secrets.json"
mkdir -p "$DIRECTORY_SHIM" "$DIRECTORY_ROOT/etc" "$DIRECTORY_ROOT/proc" "$DIRECTORY_TEST/state"

if ! output_build=$(sh "$REPOSITORY_ROOT/scripts/program-build.sh" "$DIRECTORY_BUILD" 2>&1); then
    printf '%s\n' "$output_build" >&2
    fail_test '33-secret-template' 'program build failed'
fi

printf '%s\n' 'cryptroot /dev/test none luks' > "$DIRECTORY_ROOT/etc/crypttab"
printf '%s\n' 'MemTotal:       16384 kB' > "$DIRECTORY_ROOT/proc/meminfo"
printf '%s\n' 'ID=ubuntu' > "$DIRECTORY_ROOT/etc/os-release"
printf '%s\n' '{"schema":"intent-secrets/v1","values":{"github_token":"secret-fixture-value"}}' > "$FILE_SECRETS"
chmod 600 "$FILE_SECRETS"

for tool_name in cc cmake gtk4-demo code nvim freecad orcaslicer; do
    printf '#!/bin/sh\nexit 0\n' > "$DIRECTORY_SHIM/$tool_name"
    chmod 755 "$DIRECTORY_SHIM/$tool_name"
done
for tool_name in dpkg-query rpm; do
    printf '#!/bin/sh\nexit 1\n' > "$DIRECTORY_SHIM/$tool_name"
    chmod 755 "$DIRECTORY_SHIM/$tool_name"
done
for tool_name in apt-get dnf systemctl; do
    printf '#!/bin/sh\nexit 0\n' > "$DIRECTORY_SHIM/$tool_name"
    chmod 755 "$DIRECTORY_SHIM/$tool_name"
done

python3 - "$FILE_CATALOG_SOURCE" "$DIRECTORY_TEST/catalog.json" <<'PY'
import json
import sys
data = json.load(open(sys.argv[1]))
data["providers"].append({
    "id": "ubuntu-secret-config",
    "ability": "build-c-cpp",
    "distro": "ubuntu",
    "provider": "file",
    "package": "/etc/secret.conf",
    "action_type": "file-template",
    "content": "token={{secret:github_token}}\n",
    "allowed_root": "/",
    "mode": 384,
    "replace": True,
    "secret_bearing": True,
})
open(sys.argv[2], "w").write(json.dumps(data))
PY

python3 - "$FILE_FIXTURE" "$DIRECTORY_TEST/secret-manifest.json" <<'PY'
import json
import sys
data = json.load(open(sys.argv[1]))
data["intents"][0]["abilities"][0]["provider_hints"] = ["ubuntu-secret-config"]
open(sys.argv[2], "w").write(json.dumps(data))
PY
python3 - "$FILE_FIXTURE" "$DIRECTORY_TEST/missing-secret-manifest.json" <<'PY'
import json
import sys
data = json.load(open(sys.argv[1]))
data["intents"][0]["abilities"][0]["provider_hints"] = ["ubuntu-secret-config"]
open(sys.argv[2], "w").write(json.dumps(data))
PY

if ! output_plan=$(PATH="$DIRECTORY_SHIM:$PATH" "$FILE_BINARY" plan --manifest "$DIRECTORY_TEST/secret-manifest.json" --provider-catalog "$DIRECTORY_TEST/catalog.json" --distro ubuntu --root "$DIRECTORY_ROOT" --today 2026-12-23 --json); then
    fail_test '33-secret-template' "plan failed: $output_plan"
fi

if ! output_apply=$(XDG_STATE_HOME="$DIRECTORY_TEST/state" PATH="$DIRECTORY_SHIM:$PATH" "$FILE_BINARY" apply --manifest "$DIRECTORY_TEST/secret-manifest.json" --provider-catalog "$DIRECTORY_TEST/catalog.json" --distro ubuntu --root "$DIRECTORY_ROOT" --today 2026-12-23 --secrets-file "$FILE_SECRETS" --yes --report "$DIRECTORY_TEST/report.json" --json); then
    fail_test '33-secret-template' "apply failed: $output_apply"
fi
if printf '%s\n' "$output_apply" | grep -qF 'secret-fixture-value'; then
    fail_test '33-secret-template' 'apply output leaked the secret value'
fi
grep -qF 'token=secret-fixture-value' "$DIRECTORY_ROOT/etc/secret.conf" \
    || fail_test '33-secret-template' 'secret template did not render the value'
[ "$(stat -c %a "$DIRECTORY_ROOT/etc/secret.conf")" = 600 ] \
    || fail_test '33-secret-template' 'secret template target mode is not 0600'
if grep -qF 'secret-fixture-value' "$DIRECTORY_TEST/report.json"; then
    fail_test '33-secret-template' 'apply report leaked the secret value'
fi

python3 - "$DIRECTORY_TEST/catalog.json" "$DIRECTORY_TEST/missing-catalog.json" <<'PY'
import json
import sys
data = json.load(open(sys.argv[1]))
for provider in data["providers"]:
    if provider["id"] == "ubuntu-secret-config":
        provider["content"] = "token={{secret:missing_id}}\n"
open(sys.argv[2], "w").write(json.dumps(data))
PY
if output_missing=$(XDG_STATE_HOME="$DIRECTORY_TEST/state" PATH="$DIRECTORY_SHIM:$PATH" "$FILE_BINARY" apply --manifest "$DIRECTORY_TEST/missing-secret-manifest.json" --provider-catalog "$DIRECTORY_TEST/missing-catalog.json" --distro ubuntu --root "$DIRECTORY_ROOT" --today 2026-12-23 --secrets-file "$FILE_SECRETS" --yes --report "$DIRECTORY_TEST/missing-report.json" --json 2>&1); then
    fail_test '33-secret-template' 'missing secret reference was accepted'
fi
rm -f "$DIRECTORY_ROOT/etc/secret.conf"
if XDG_STATE_HOME="$DIRECTORY_TEST/state" PATH="$DIRECTORY_SHIM:$PATH" "$FILE_BINARY" apply --manifest "$DIRECTORY_TEST/missing-secret-manifest.json" --provider-catalog "$DIRECTORY_TEST/missing-catalog.json" --distro ubuntu --root "$DIRECTORY_ROOT" --today 2026-12-23 --secrets-file "$FILE_SECRETS" --yes --report "$DIRECTORY_TEST/missing-report.json" --json >/dev/null 2>&1; then
    fail_test '33-secret-template' 'missing secret reference was accepted after cleanup'
fi
[ ! -e "$DIRECTORY_ROOT/etc/secret.conf" ] \
    || fail_test '33-secret-template' 'missing secret reference changed the target'

test_output_cleanup "$DIRECTORY_TEST"
echo '33-secret-template: ok'
exit 0
