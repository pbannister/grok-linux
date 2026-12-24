#!/bin/sh
#
# Desktop check test: mime-default and gnome-extension-enabled probes with
# fixture command shims for matching, mismatched, and unavailable desktop state.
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
DIRECTORY_ROOT="$DIRECTORY_TEST/root"
DIRECTORY_COMMON="$DIRECTORY_TEST/common-bin"
DIRECTORY_GOOD="$DIRECTORY_TEST/good-bin"
DIRECTORY_BAD="$DIRECTORY_TEST/bad-bin"
DIRECTORY_UNAVAILABLE="$DIRECTORY_TEST/unavailable-bin"
FILE_BINARY="$DIRECTORY_BUILD/bin/linux-engram"
FILE_FIXTURE="$REPOSITORY_ROOT/dataflow.in/intent-v0-example.json"
mkdir -p "$DIRECTORY_ROOT/etc" "$DIRECTORY_ROOT/proc" "$DIRECTORY_COMMON" \
    "$DIRECTORY_GOOD" "$DIRECTORY_BAD" "$DIRECTORY_UNAVAILABLE"

if ! output_build=$(sh "$REPOSITORY_ROOT/scripts/program-build.sh" "$DIRECTORY_BUILD" 2>&1); then
    printf '%s\n' "$output_build" >&2
    fail_test '32-desktop-checks' 'program build failed'
fi

printf '%s\n' 'cryptroot /dev/test none luks' > "$DIRECTORY_ROOT/etc/crypttab"
printf '%s\n' 'MemTotal:       16384 kB' > "$DIRECTORY_ROOT/proc/meminfo"

for tool_name in cc cmake gtk4-demo code nvim freecad orcaslicer; do
    printf '#!/bin/sh\nexit 0\n' > "$DIRECTORY_COMMON/$tool_name"
    chmod 755 "$DIRECTORY_COMMON/$tool_name"
done

cat > "$DIRECTORY_GOOD/xdg-mime" <<'EOF'
#!/bin/sh
printf '%s\n' 'org.example.Text.desktop'
EOF
cat > "$DIRECTORY_GOOD/gsettings" <<'EOF'
#!/bin/sh
printf '%s\n' "['other@example.com', 'example@example.com']"
EOF
cat > "$DIRECTORY_BAD/xdg-mime" <<'EOF'
#!/bin/sh
printf '%s\n' 'org.example.Other.desktop'
EOF
cat > "$DIRECTORY_BAD/gsettings" <<'EOF'
#!/bin/sh
printf '%s\n' "['other@example.com']"
EOF
cat > "$DIRECTORY_UNAVAILABLE/xdg-mime" <<'EOF'
#!/bin/sh
exit 127
EOF
cat > "$DIRECTORY_UNAVAILABLE/gsettings" <<'EOF'
#!/bin/sh
exit 127
EOF
chmod 755 "$DIRECTORY_GOOD/xdg-mime" "$DIRECTORY_GOOD/gsettings" \
    "$DIRECTORY_BAD/xdg-mime" "$DIRECTORY_BAD/gsettings" \
    "$DIRECTORY_UNAVAILABLE/xdg-mime" "$DIRECTORY_UNAVAILABLE/gsettings"

python3 - "$FILE_FIXTURE" "$DIRECTORY_TEST/desktop-checks.json" <<'PY'
import json
import pathlib
import sys
source = pathlib.Path(sys.argv[1])
target = pathlib.Path(sys.argv[2])
data = json.loads(source.read_text())
data["intents"][0]["abilities"][0]["checks"] = [
    {
        "type": "mime-default",
        "mime": "text/plain",
        "desktop": "org.example.Text.desktop",
    },
    {
        "type": "xdg-handler",
        "mime": "text/plain",
        "desktop": "org.example.Text.desktop",
    },
    {
        "type": "gnome-extension-enabled",
        "name": "example@example.com",
    },
]
target.write_text(json.dumps(data))
invalid = json.loads(json.dumps(data))
del invalid["intents"][0]["abilities"][0]["checks"][0]["desktop"]
pathlib.Path(sys.argv[2]).with_name("desktop-checks-invalid.json").write_text(
    json.dumps(invalid)
)
PY

if "$FILE_BINARY" validate --manifest "$DIRECTORY_TEST/desktop-checks-invalid.json" --json >/dev/null 2>&1; then
    fail_test '32-desktop-checks' 'desktop check missing required fields passed validation'
fi

if ! output_good=$(PATH="$DIRECTORY_GOOD:$DIRECTORY_COMMON:$PATH" "$FILE_BINARY" check --manifest "$DIRECTORY_TEST/desktop-checks.json" --root "$DIRECTORY_ROOT" --today 2026-12-23 --json); then
    fail_test '32-desktop-checks' "matching desktop state failed: $output_good"
fi
printf '%s\n' "$output_good" | python3 -c '
import json, sys
d = json.load(sys.stdin)
checks = d["results"][0]["checks"]
assert len(checks) == 3
assert checks[0]["type"] == "mime-default"
assert checks[0]["status"] == "PASS"
assert checks[1]["type"] == "xdg-handler"
assert checks[1]["status"] == "PASS"
assert checks[2]["type"] == "gnome-extension-enabled"
assert checks[2]["status"] == "PASS"
' || fail_test '32-desktop-checks' 'matching desktop state result is wrong'

if output_bad=$(PATH="$DIRECTORY_BAD:$DIRECTORY_COMMON:$PATH" "$FILE_BINARY" check --manifest "$DIRECTORY_TEST/desktop-checks.json" --root "$DIRECTORY_ROOT" --today 2026-12-23 --json); then
    fail_test '32-desktop-checks' 'mismatched desktop state passed'
fi
printf '%s\n' "$output_bad" | python3 -c '
import json, sys
d = json.load(sys.stdin)
checks = d["results"][0]["checks"]
assert checks[0]["status"] == "FAIL"
assert checks[1]["status"] == "FAIL"
assert checks[2]["status"] == "FAIL"
' || fail_test '32-desktop-checks' 'mismatched desktop state result is wrong'

if ! output_unavailable=$(PATH="$DIRECTORY_UNAVAILABLE:$DIRECTORY_COMMON:$PATH" "$FILE_BINARY" check --manifest "$DIRECTORY_TEST/desktop-checks.json" --root "$DIRECTORY_ROOT" --today 2026-12-23 --json); then
    fail_test '32-desktop-checks' "unavailable desktop state failed: $output_unavailable"
fi
printf '%s\n' "$output_unavailable" | python3 -c '
import json, sys
d = json.load(sys.stdin)
checks = d["results"][0]["checks"]
assert checks[0]["status"] == "UNKNOWN"
assert checks[1]["status"] == "UNKNOWN"
assert checks[2]["status"] == "UNKNOWN"
' || fail_test '32-desktop-checks' 'unavailable desktop state result is wrong'

test_output_cleanup "$DIRECTORY_TEST"
echo '32-desktop-checks: ok'
exit 0
