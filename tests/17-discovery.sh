#!/bin/sh
#
# Read-only discovery test: runs linux-engram discover against synthetic Ubuntu,
# Fedora, and minimal host trees, checking evidence, confidence, residue,
# rule provenance, sanitization, and output-file behavior.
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
DIRECTORY_UBUNTU="$DIRECTORY_TEST/ubuntu"
DIRECTORY_FEDORA="$DIRECTORY_TEST/fedora"
DIRECTORY_MINIMAL="$DIRECTORY_TEST/minimal"

if ! output_build=$(sh "$REPOSITORY_ROOT/scripts/program-build.sh" "$DIRECTORY_BUILD" 2>&1); then
    printf '%s\n' "$output_build" >&2
    fail_test '17-discovery' 'program build failed'
fi

mkdir -p "$DIRECTORY_UBUNTU/etc" "$DIRECTORY_UBUNTU/proc/sys/kernel" \
    "$DIRECTORY_UBUNTU/var/lib/dpkg" "$DIRECTORY_UBUNTU/usr/share/applications" \
    "$DIRECTORY_UBUNTU/etc/systemd/system" "$DIRECTORY_UBUNTU/home/alice/.ssh" \
    "$DIRECTORY_UBUNTU/home/alice/.config/google-chrome" \
    "$DIRECTORY_FEDORA/etc" "$DIRECTORY_FEDORA/etc/systemd/system" \
    "$DIRECTORY_MINIMAL/etc"

printf '%s\n' 'ID=ubuntu' 'VERSION_ID="26.04"' > "$DIRECTORY_UBUNTU/etc/os-release"
printf '%s\n' '7.0.0-test' > "$DIRECTORY_UBUNTU/proc/sys/kernel/osrelease"
printf '%s\n' 'MemTotal:       16384 kB' > "$DIRECTORY_UBUNTU/proc/meminfo"
cat > "$DIRECTORY_UBUNTU/var/lib/dpkg/status" <<'EOF'
Package: build-essential
Status: install ok installed

Package: llama.cpp
Status: install ok installed

Package: freecad
Status: install ok installed

Package: linux-image-old
Status: install ok installed

Package: removed-package
Status: deinstall ok config-files
EOF
printf '%s\n' '[Desktop Entry]' 'Name=Code' 'Exec=/home/alice/bin/code' \
    > "$DIRECTORY_UBUNTU/usr/share/applications/code.desktop"
printf '%s\n' '' > "$DIRECTORY_UBUNTU/etc/systemd/system/llama.service"
printf '%s\n' 'SECRET_HISTORY' > "$DIRECTORY_UBUNTU/home/alice/.bash_history"
printf '%s\n' 'SECRET_PRIVATE_KEY' > "$DIRECTORY_UBUNTU/home/alice/.ssh/id_rsa"
printf '%s\n' 'SECRET_COOKIE' > "$DIRECTORY_UBUNTU/home/alice/.config/google-chrome/History"
printf '%s\n' 'ID=fedora' 'VERSION_ID="41"' > "$DIRECTORY_FEDORA/etc/os-release"
printf '%s\n' '' > "$DIRECTORY_FEDORA/etc/systemd/system/llama.service"
printf '%s\n' 'ID=minimal' > "$DIRECTORY_MINIMAL/etc/os-release"

if ! output_ubuntu=$("$FILE_BINARY" discover --root "$DIRECTORY_UBUNTU" --format json); then
    fail_test '17-discovery' "ubuntu discovery failed: $output_ubuntu"
fi
printf '%s\n' "$output_ubuntu" | python3 -c '
import json, sys
d = json.load(sys.stdin)
assert d["schema"] == "intent-discover/v1"
assert d["rule_catalog"] == {"namespace": "intent-rules", "version": "v1"}
ids = {item["id"] for item in d["intents"]}
assert {"development-workstation", "local-ai", "cad-manufacturing"} <= ids
assert any(item["id"] == "old-kernel-packages" for item in d["residue"])
assert all(item["fired_rules"] for item in d["intents"])
assert all(item["evidence"] for item in d["intents"])
assert "SECRET_HISTORY" not in json.dumps(d)
assert "SECRET_PRIVATE_KEY" not in json.dumps(d)
assert "SECRET_COOKIE" not in json.dumps(d)
assert "/home/alice" not in json.dumps(d)
' || fail_test '17-discovery' 'ubuntu discovery output has the wrong shape or leaks data'

if ! output_fedora=$("$FILE_BINARY" discover --root "$DIRECTORY_FEDORA" --format json); then
    fail_test '17-discovery' "fedora discovery failed: $output_fedora"
fi
printf '%s\n' "$output_fedora" | python3 -c '
import json, sys
d = json.load(sys.stdin)
assert d["schema"] == "intent-discover/v1"
assert any(item["id"] == "local-ai" for item in d["intents"])
' || fail_test '17-discovery' 'fedora discovery output has the wrong shape'

if ! output_minimal=$("$FILE_BINARY" discover --root "$DIRECTORY_MINIMAL" --format json); then
    fail_test '17-discovery' "minimal discovery failed: $output_minimal"
fi
printf '%s\n' "$output_minimal" | python3 -c '
import json, sys
d = json.load(sys.stdin)
assert d["schema"] == "intent-discover/v1"
assert d["intents"] == []
' || fail_test '17-discovery' 'minimal discovery output has the wrong shape'

if ! output_text=$("$FILE_BINARY" discover --root "$DIRECTORY_UBUNTU" --format text); then
    fail_test '17-discovery' "text discovery failed: $output_text"
fi
printf '%s\n' "$output_text" | grep -qF 'intent development-workstation' \
    || fail_test '17-discovery' 'text discovery missing intent line'

FILE_OUTPUT="$DIRECTORY_TEST/proposal.json"
"$FILE_BINARY" discover --root "$DIRECTORY_UBUNTU" --json --output "$FILE_OUTPUT" >/dev/null \
    || fail_test '17-discovery' 'discovery output file write failed'
python3 -c 'import json,sys; d=json.load(open(sys.argv[1])); assert d["schema"]=="intent-discover/v1"' "$FILE_OUTPUT" \
    || fail_test '17-discovery' 'discovery output file has the wrong shape'

FILE_TESTS="$DIRECTORY_BUILD/bin/discovery_tests"
[ -x "$FILE_TESTS" ] || fail_test '17-discovery' 'discovery_tests binary was not built'
if ! output_tests=$("$FILE_TESTS" "$DIRECTORY_UBUNTU" 2>&1); then
    printf '%s\n' "$output_tests" >&2
    fail_test '17-discovery' 'discovery_tests failed'
fi

test_output_cleanup "$DIRECTORY_TEST"
echo '17-discovery: ok'
exit 0
