#!/bin/sh
#
# Distribution-matrix test: plan coverage for Ubuntu, Fedora, Arch, Omarchy,
# and openSUSE fixtures, including distro auto-detection and provider selection.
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
mkdir -p "$DIRECTORY_SHIM" "$DIRECTORY_ROOT/etc" "$DIRECTORY_ROOT/proc"

if ! output_build=$(sh "$REPOSITORY_ROOT/scripts/program-build.sh" "$DIRECTORY_BUILD" 2>&1); then
    printf '%s\n' "$output_build" >&2
    fail_test '21-distro-matrix' 'program build failed'
fi

for tool_name in pacman dpkg-query rpm; do
    printf '#!/bin/sh\nexit 1\n' > "$DIRECTORY_SHIM/$tool_name"
    chmod 755 "$DIRECTORY_SHIM/$tool_name"
done
printf '%s\n' 'cryptroot /dev/test none luks' > "$DIRECTORY_ROOT/etc/crypttab"
printf '%s\n' 'MemTotal:       16384 kB' > "$DIRECTORY_ROOT/proc/meminfo"

for distro_name in ubuntu fedora arch opensuse omarchy; do
    if ! output_plan=$(PATH="$DIRECTORY_SHIM:$PATH" "$FILE_BINARY" plan --manifest "$FILE_FIXTURE" --root "$DIRECTORY_ROOT" --today 2026-12-23 --distro "$distro_name" --json); then
        fail_test '21-distro-matrix' "plan failed for $distro_name: $output_plan"
    fi
    printf '%s\n' "$output_plan" | python3 -c '
import json, sys
d = json.load(sys.stdin)
assert d["schema"] == "intent-plan/v1"
assert d["distro"] == sys.argv[1]
assert len(d["actions"]) == 4
assert d["gaps"] == []
' "$distro_name" || fail_test '21-distro-matrix' "plan shape wrong for $distro_name"
done

printf '%s\n' 'ID=arch' > "$DIRECTORY_ROOT/etc/os-release"
if ! output_arch=$(PATH="$DIRECTORY_SHIM:$PATH" "$FILE_BINARY" plan --manifest "$FILE_FIXTURE" --root "$DIRECTORY_ROOT" --today 2026-12-23 --json); then
    fail_test '21-distro-matrix' 'auto-detect arch failed'
fi
printf '%s\n' "$output_arch" | python3 -c 'import json,sys; d=json.load(sys.stdin); assert d["distro"]=="arch"; assert all(a["provider"]=="pacman" for a in d["actions"])' \
    || fail_test '21-distro-matrix' 'auto-detected arch plan is wrong'

printf '%s\n' 'ID=omarchy' 'ID_LIKE=arch' > "$DIRECTORY_ROOT/etc/os-release"
if ! output_omarchy=$(PATH="$DIRECTORY_SHIM:$PATH" "$FILE_BINARY" plan --manifest "$FILE_FIXTURE" --root "$DIRECTORY_ROOT" --today 2026-12-23 --json); then
    fail_test '21-distro-matrix' 'auto-detect omarchy failed'
fi
printf '%s\n' "$output_omarchy" | python3 -c 'import json,sys; d=json.load(sys.stdin); assert d["distro"]=="omarchy"; assert all(a["provider"]=="pacman" for a in d["actions"]); assert any(a["id"]=="build-c-cpp-omarchy-build-essential" for a in d["actions"])' \
    || fail_test '21-distro-matrix' 'auto-detected omarchy plan is wrong'

printf '%s\n' 'ID="opensuse-leap"' > "$DIRECTORY_ROOT/etc/os-release"
if ! output_suse=$(PATH="$DIRECTORY_SHIM:$PATH" "$FILE_BINARY" plan --manifest "$FILE_FIXTURE" --root "$DIRECTORY_ROOT" --today 2026-12-23 --json); then
    fail_test '21-distro-matrix' 'auto-detect opensuse failed'
fi
printf '%s\n' "$output_suse" | python3 -c 'import json,sys; d=json.load(sys.stdin); assert d["distro"]=="opensuse"; assert all(a["provider"]=="zypper" for a in d["actions"])' \
    || fail_test '21-distro-matrix' 'auto-detected opensuse plan is wrong'

test_output_cleanup "$DIRECTORY_TEST"
echo '21-distro-matrix: ok'
exit 0
