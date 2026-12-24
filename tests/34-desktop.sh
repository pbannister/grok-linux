#!/bin/sh
#
# Desktop tool test: optional GTK build, XDG storage and draft logic, CLI
# composition with conflict resolution, desktop installation, and smoke launch.
#
# Tier: tool-gated (cmake, C++ compiler, python3, pkg-config, gtk4).
set -eu

DIRECTORY_SCRIPT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPOSITORY_ROOT=$(CDPATH= cd -- "$DIRECTORY_SCRIPT/.." && pwd)

. "$DIRECTORY_SCRIPT/lib/test_helpers.sh"
skip_unless_tool cmake
skip_unless_tool python3
skip_unless_tool pkg-config
if ! pkg-config --exists gtk4; then
    skip_test 'missing tool: gtk4'
fi
if ! command -v c++ >/dev/null 2>&1 \
        && ! command -v g++ >/dev/null 2>&1 \
        && ! command -v clang++ >/dev/null 2>&1; then
    skip_test 'missing tool: c++'
fi

DIRECTORY_TEST=$(test_output_directory)
DIRECTORY_BUILD="$DIRECTORY_TEST/build"
FILE_BINARY="$DIRECTORY_BUILD/bin/linux-engram"
FILE_DESKTOP="$DIRECTORY_BUILD/bin/linux-engram-desktop"
FILE_FIXTURE="$REPOSITORY_ROOT/dataflow.in/intent-v0-example.json"
mkdir -p "$DIRECTORY_TEST/home" "$DIRECTORY_TEST/xdg-state" \
    "$DIRECTORY_TEST/xdg-runtime"

if ! output_build=$(sh "$REPOSITORY_ROOT/scripts/program-build.sh" "$DIRECTORY_BUILD" 2>&1); then
    printf '%s\n' "$output_build" >&2
    fail_test '34-desktop' 'program build failed'
fi
[ -x "$FILE_BINARY" ] || fail_test '34-desktop' 'CLI binary missing'
[ -x "$FILE_DESKTOP" ] || fail_test '34-desktop' 'desktop binary missing'

if ! output_tests=$(HOME="$DIRECTORY_TEST/home" "$DIRECTORY_BUILD/bin/desktop_tests" \
        "$DIRECTORY_TEST/core" 2>&1); then
    printf '%s\n' "$output_tests" >&2
    fail_test '34-desktop' 'desktop core tests failed'
fi

python3 - "$FILE_FIXTURE" "$DIRECTORY_TEST" <<'PY'
import json
import pathlib
import sys
fixture = pathlib.Path(sys.argv[1])
out = pathlib.Path(sys.argv[2])
data = json.loads(fixture.read_text())
first = json.loads(json.dumps(data))
first["host"] = "workstation"
first["intents"][0]["preferences"]["editors"] = ["vscode", "nvim"]
second = json.loads(json.dumps(data))
second["host"] = "laptop"
second["intents"][0]["preferences"]["editors"] = ["vscode"]
(out / "workstation.json").write_text(json.dumps(first))
(out / "laptop.json").write_text(json.dumps(second))
selection = {
    "schema": "intent-selection/v1",
    "items": [
        {"source": str(out / "workstation.json"), "intent": "development-workstation",
         "ability": "build-c-cpp"},
        {"source": str(out / "laptop.json"), "intent": "development-workstation",
         "ability": "edit-code"},
        {"source": str(out / "laptop.json"), "intent": "cad-manufacturing",
         "ability": "parametric-cad"},
    ],
    "decisions": {},
}
(out / "selection.json").write_text(json.dumps(selection))
resolved = json.loads(json.dumps(selection))
resolved["decisions"] = {
    "intents.development-workstation.preferences.editors": 1,
    "intents.development-workstation.title": 0,
    "intents.development-workstation.required": 0,
}
(out / "selection-resolved.json").write_text(json.dumps(resolved))
PY

sha_before=$(sha256sum "$DIRECTORY_TEST/workstation.json" "$DIRECTORY_TEST/laptop.json")

if output_conflicts=$("$FILE_BINARY" compose --source "$DIRECTORY_TEST/workstation.json" \
        --source "$DIRECTORY_TEST/laptop.json" --selection "$DIRECTORY_TEST/selection.json" --json); then
    fail_test '34-desktop' 'composition accepted unresolved conflicts'
fi
printf '%s\n' "$output_conflicts" | python3 -c '
import json, sys
d = json.load(sys.stdin)
assert d["schema"] == "intent-compose/v1"
assert d["status"] == "conflicts"
assert any(c["path"] == "intents.development-workstation.preferences.editors" for c in d["conflicts"])
' || fail_test '34-desktop' 'conflict response is wrong'

if ! output_compose=$("$FILE_BINARY" compose --source "$DIRECTORY_TEST/workstation.json" \
        --source "$DIRECTORY_TEST/laptop.json" --selection "$DIRECTORY_TEST/selection-resolved.json" \
        --output "$DIRECTORY_TEST/draft.json" --json); then
    fail_test '34-desktop' "composition failed: $output_compose"
fi
printf '%s\n' "$output_compose" | python3 -c '
import json, sys
d = json.load(sys.stdin)
assert d["status"] == "ok"
assert len(d["draft"]["intents"]) == 2
assert sum(len(i["abilities"]) for i in d["draft"]["intents"]) == 3
' || fail_test '34-desktop' 'composed draft is wrong'
sha_after=$(sha256sum "$DIRECTORY_TEST/workstation.json" "$DIRECTORY_TEST/laptop.json")
[ "$sha_before" = "$sha_after" ] || fail_test '34-desktop' 'composition modified source files'
if ! output_validate=$("$FILE_BINARY" validate --manifest "$DIRECTORY_TEST/draft.json" --json); then
    fail_test '34-desktop' "composed draft did not validate: $output_validate"
fi
printf '%s\n' "$output_validate" | python3 -c 'import json,sys; assert json.load(sys.stdin)["valid"] is True' \
    || fail_test '34-desktop' 'validated composed draft reported invalid'

PREFIX="$DIRECTORY_TEST/prefix" XDG_DATA_HOME="$DIRECTORY_TEST/xdg-data" \
    HOME="$DIRECTORY_TEST/home" \
    sh "$REPOSITORY_ROOT/scripts/program-desktop-install.sh" "$FILE_DESKTOP" >/dev/null \
    || fail_test '34-desktop' 'desktop install failed'
FILE_ENTRY="$DIRECTORY_TEST/xdg-data/applications/us.bannister.LinuxEngram.desktop"
FILE_ICON="$DIRECTORY_TEST/xdg-data/icons/hicolor/scalable/apps/us.bannister.LinuxEngram.svg"
[ -f "$FILE_ENTRY" ] || fail_test '34-desktop' 'desktop entry missing'
[ -f "$FILE_ICON" ] || fail_test '34-desktop' 'desktop icon missing'
if grep -q '^MimeType=' "$FILE_ENTRY"; then
    fail_test '34-desktop' 'desktop entry claims a MIME association'
fi
[ ! -f "$DIRECTORY_TEST/xdg-data/applications/mimeapps.list" ] \
    || fail_test '34-desktop' 'desktop install changed default MIME handlers'
if command -v desktop-file-validate >/dev/null 2>&1; then
    desktop-file-validate "$FILE_ENTRY" \
        || fail_test '34-desktop' 'desktop entry validation failed'
fi
"$DIRECTORY_TEST/prefix/bin/linux-engram-desktop" --version | grep -q 'linux-engram-desktop' \
    || fail_test '34-desktop' 'installed desktop binary version failed'

if command -v xvfb-run >/dev/null 2>&1; then
    if ! output_smoke=$(HOME="$DIRECTORY_TEST/home" \
            XDG_CONFIG_HOME="$DIRECTORY_TEST/xdg-config" \
            XDG_DATA_HOME="$DIRECTORY_TEST/xdg-data" \
            XDG_STATE_HOME="$DIRECTORY_TEST/xdg-state" \
            XDG_CACHE_HOME="$DIRECTORY_TEST/xdg-cache" \
            XDG_RUNTIME_DIR="$DIRECTORY_TEST/xdg-runtime" \
            MESA_SHADER_CACHE_DISABLE=true GDK_BACKEND=x11 \
            xvfb-run -a "$FILE_DESKTOP" --smoke-test 2>&1); then
        printf '%s\n' "$output_smoke" >&2
        fail_test '34-desktop' 'desktop smoke launch failed'
    fi
fi

test_output_cleanup "$DIRECTORY_TEST"
echo '34-desktop: ok'
exit 0
