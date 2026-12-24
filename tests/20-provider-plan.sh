#!/bin/sh
#
# Provider/planner test: embedded and override catalogs, provenance checksums,
# native-first selection, explicit pins, fallback, conflicts, unsupported
# abilities, and hardware requirement checks.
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
FILE_CATALOG="$REPOSITORY_ROOT/sources/data/provider_catalog.json"
mkdir -p "$DIRECTORY_SHIM" "$DIRECTORY_ROOT/proc" "$DIRECTORY_ROOT/etc"

if ! output_build=$(sh "$REPOSITORY_ROOT/scripts/program-build.sh" "$DIRECTORY_BUILD" 2>&1); then
    printf '%s\n' "$output_build" >&2
    fail_test '20-provider-plan' 'program build failed'
fi

for tool_name in dpkg-query rpm; do
    printf '#!/bin/sh\nexit 1\n' > "$DIRECTORY_SHIM/$tool_name"
    chmod 755 "$DIRECTORY_SHIM/$tool_name"
done
printf '%s\n' 'MemTotal:       16384 kB' > "$DIRECTORY_ROOT/proc/meminfo"
printf '%s\n' 'ID=ubuntu' > "$DIRECTORY_ROOT/etc/os-release"
printf '%s\n' 'cryptroot /dev/test none luks' > "$DIRECTORY_ROOT/etc/crypttab"

python3 - "$FILE_FIXTURE" "$FILE_CATALOG" "$DIRECTORY_TEST" <<'PY'
import copy
import json
import pathlib
import sys

fixture_path = pathlib.Path(sys.argv[1])
catalog_path = pathlib.Path(sys.argv[2])
outdir = pathlib.Path(sys.argv[3])
fixture = json.loads(fixture_path.read_text())
catalog = json.loads(catalog_path.read_text())

def write(name, obj):
    (outdir / name).write_text(json.dumps(obj, indent=2))

override = copy.deepcopy(catalog)
override["version"] = "v2"
override["providers"].append({
    "id": "flatpak-build-c-cpp",
    "ability": "build-c-cpp",
    "distro": "ubuntu",
    "provider": "flatpak",
    "package": "org.example.Dev",
    "app_layer": "flatpak",
    "version_floor": "",
    "proprietary": False,
    "hardware_requirements": {},
    "manual_steps": [],
    "check_refs": []
})
override["providers"].append({
    "id": "ubuntu-build-essential-alt",
    "ability": "build-c-cpp",
    "distro": "ubuntu",
    "provider": "apt",
    "package": "build-essential-alt",
    "app_layer": "native",
    "version_floor": "",
    "proprietary": False,
    "hardware_requirements": {},
    "manual_steps": [],
    "check_refs": []
})
write("override-v2.json", override)

fallback = copy.deepcopy(catalog)
fallback["version"] = "v3"
fallback["providers"] = [
    p for p in fallback["providers"]
    if not (p["id"] == "ubuntu-orcaslicer")
]
fallback["providers"].append({
    "id": "fallback-orcaslicer",
    "ability": "slicing",
    "distro": "ubuntu",
    "provider": "apt",
    "package": "orcaslicer-appimage",
    "app_layer": "appimage",
    "version_floor": "",
    "proprietary": False,
    "hardware_requirements": {},
    "manual_steps": [],
    "check_refs": []
})
write("override-fallback.json", fallback)

missing = copy.deepcopy(catalog)
missing["version"] = "v4"
missing["providers"] = [
    p for p in missing["providers"]
    if not (p["ability"] == "slicing" and p["distro"] == "ubuntu")
]
write("override-missing.json", missing)

hardware = copy.deepcopy(catalog)
hardware["version"] = "v5"
for provider in hardware["providers"]:
    if provider["id"] == "ubuntu-build-essential":
        provider["hardware_requirements"] = {"memory_mb_min": 100000}
write("override-hardware.json", hardware)

hint_alt = copy.deepcopy(fixture)
hint_alt["intents"][0]["abilities"][0]["provider_hints"] = ["ubuntu-build-essential-alt"]
write("hint-alt.json", hint_alt)

hint_apt = copy.deepcopy(fixture)
hint_apt["intents"][0]["abilities"][0]["provider_hints"] = ["apt"]
write("hint-apt.json", hint_apt)

pinned_v1 = copy.deepcopy(fixture)
pinned_v1["provider_catalog"] = "intent-provider-catalog/v1"
write("pinned-v1.json", pinned_v1)

pinned_v2 = copy.deepcopy(fixture)
pinned_v2["provider_catalog"] = "intent-provider-catalog/v2"
write("pinned-v2.json", pinned_v2)
PY

run_plan_json() {
    PATH="$DIRECTORY_SHIM:$PATH" "$FILE_BINARY" plan --root "$DIRECTORY_ROOT" --today 2026-12-23 "$@"
}

if ! output_base=$(run_plan_json --manifest "$FILE_FIXTURE" --distro ubuntu --json); then
    fail_test '20-provider-plan' "base plan failed: $output_base"
fi
printf '%s\n' "$output_base" | python3 -c '
import json, sys
d = json.load(sys.stdin)
assert d["schema"] == "intent-plan/v1"
assert len(d["actions"]) == 4 and d["gaps"] == []
assert len(d["plan_digest"]) == 64
assert {"intent_catalog", "provider_catalog", "rule_catalog", "tool_version", "distro", "check_results"} <= set(d["provenance"])
assert any(a["id"] == "build-c-cpp-ubuntu-build-essential" for a in d["actions"])
' || fail_test '20-provider-plan' 'base plan output has the wrong shape'

if ! output_override=$(run_plan_json --manifest "$FILE_FIXTURE" --distro ubuntu --provider-catalog "$DIRECTORY_TEST/override-v2.json" --json); then
    fail_test '20-provider-plan' "override plan failed: $output_override"
fi
python3 - "$DIRECTORY_TEST/override-v2.json" "$output_override" <<'PY'
import hashlib
import json
import pathlib
import sys

catalog_path = pathlib.Path(sys.argv[1])
d = json.loads(sys.argv[2])
expected = hashlib.sha256(catalog_path.read_bytes()).hexdigest()
assert d["provenance"]["provider_catalog"]["version"] == "v2"
assert d["provenance"]["provider_catalog"]["checksum"] == expected
assert any(a["id"] == "build-c-cpp-ubuntu-build-essential" for a in d["actions"])
assert not any(a["id"] == "build-c-cpp-flatpak-build-c-cpp" for a in d["actions"])
PY

if ! output_pin=$(run_plan_json --manifest "$DIRECTORY_TEST/hint-alt.json" --distro ubuntu --provider-catalog "$DIRECTORY_TEST/override-v2.json" --json); then
    fail_test '20-provider-plan' "explicit pin plan failed: $output_pin"
fi
printf '%s\n' "$output_pin" | python3 -c '
import json, sys
d = json.load(sys.stdin)
a = next(a for a in d["actions"] if a["ability"] == "build-c-cpp")
assert a["id"] == "build-c-cpp-ubuntu-build-essential-alt"
assert a["reason"] == "explicit provider pin"
' || fail_test '20-provider-plan' 'explicit pin was not selected'

if output_conflict=$(run_plan_json --manifest "$DIRECTORY_TEST/hint-apt.json" --distro ubuntu --provider-catalog "$DIRECTORY_TEST/override-v2.json" --json 2>&1); then
    fail_test '20-provider-plan' 'conflicting provider hints were accepted'
fi
printf '%s\n' "$output_conflict" | python3 -c 'import json,sys; d=json.loads(sys.stdin.read()); assert any("conflicting" in g["reason"] for g in d["gaps"])' \
    || fail_test '20-provider-plan' "conflict gap missing: $output_conflict"

if ! output_fallback=$(run_plan_json --manifest "$FILE_FIXTURE" --distro ubuntu --provider-catalog "$DIRECTORY_TEST/override-fallback.json" --json); then
    fail_test '20-provider-plan' "fallback plan failed: $output_fallback"
fi
printf '%s\n' "$output_fallback" | python3 -c '
import json, sys
d = json.load(sys.stdin)
a = next(a for a in d["actions"] if a["ability"] == "slicing")
assert a["id"] == "slicing-fallback-orcaslicer" and a["reason"] == "fallback provider"
' || fail_test '20-provider-plan' 'fallback provider was not selected'

if output_missing=$(run_plan_json --manifest "$FILE_FIXTURE" --distro ubuntu --provider-catalog "$DIRECTORY_TEST/override-missing.json" --json 2>&1); then
    fail_test '20-provider-plan' 'unsupported ability returned success'
fi
printf '%s\n' "$output_missing" | python3 -c 'import json,sys; d=json.loads(sys.stdin.read()); assert any(g["ability"]=="slicing" and "no provider" in g["reason"] for g in d["gaps"])' \
    || fail_test '20-provider-plan' "unsupported ability gap missing: $output_missing"

if output_hardware=$(run_plan_json --manifest "$FILE_FIXTURE" --distro ubuntu --provider-catalog "$DIRECTORY_TEST/override-hardware.json" --json 2>&1); then
    fail_test '20-provider-plan' 'unmet hardware requirement returned success'
fi
printf '%s\n' "$output_hardware" | python3 -c 'import json,sys; d=json.loads(sys.stdin.read()); assert any(g["ability"]=="build-c-cpp" and "memory requirement not met" in g["reason"] for g in d["gaps"])' \
    || fail_test '20-provider-plan' "hardware gap missing: $output_hardware"

if ! run_plan_json --manifest "$DIRECTORY_TEST/pinned-v1.json" --distro ubuntu --json >/dev/null; then
    fail_test '20-provider-plan' 'compatible embedded provider catalog pin failed'
fi
if ! run_plan_json --manifest "$DIRECTORY_TEST/pinned-v2.json" --distro ubuntu --provider-catalog "$DIRECTORY_TEST/override-v2.json" --json >/dev/null; then
    fail_test '20-provider-plan' 'compatible override provider catalog pin failed'
fi
if run_plan_json --manifest "$DIRECTORY_TEST/pinned-v2.json" --distro ubuntu --json >/dev/null 2>&1; then
    fail_test '20-provider-plan' 'incompatible embedded provider catalog pin was accepted'
fi
if run_plan_json --manifest "$DIRECTORY_TEST/pinned-v1.json" --distro ubuntu --provider-catalog "$DIRECTORY_TEST/override-v2.json" --json >/dev/null 2>&1; then
    fail_test '20-provider-plan' 'incompatible override provider catalog pin was accepted'
fi
if ! PATH="$DIRECTORY_SHIM:$PATH" "$FILE_BINARY" validate --manifest "$FILE_FIXTURE" --provider-catalog "$DIRECTORY_TEST/override-v2.json" --json >/dev/null; then
    fail_test '20-provider-plan' 'validate rejected a valid provider catalog override'
fi

test_output_cleanup "$DIRECTORY_TEST"
echo '20-provider-plan: ok'
exit 0
