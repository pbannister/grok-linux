#!/bin/sh
#
# Export/import/diff test: canonical manifest and strict checksum sidecar,
# overwrite and tamper refusals, import output behavior, offline bundle output,
# and diff clean/drift classification.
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
FILE_OUT="$DIRECTORY_TEST/out/intent.json"
FILE_SHA="$DIRECTORY_TEST/out/intent.json.sha256"
FILE_IMPORTED="$DIRECTORY_TEST/out/imported.json"
FILE_BUNDLE="$DIRECTORY_TEST/out/bundle.json"
mkdir -p "$DIRECTORY_SHIM" "$DIRECTORY_ROOT/etc"

if ! output_build=$(sh "$REPOSITORY_ROOT/scripts/program-build.sh" "$DIRECTORY_BUILD" 2>&1); then
    printf '%s\n' "$output_build" >&2
    fail_test '61-export-import-diff' 'program build failed'
fi

for tool_name in cc cmake gtk4-demo code nvim freecad orcaslicer; do
    printf '#!/bin/sh\nexit 0\n' > "$DIRECTORY_SHIM/$tool_name"
    chmod 755 "$DIRECTORY_SHIM/$tool_name"
done
printf '%s\n' 'cryptroot /dev/test none luks' > "$DIRECTORY_ROOT/etc/crypttab"

if ! "$FILE_BINARY" export --manifest "$FILE_FIXTURE" --output "$FILE_OUT" --checksum "$FILE_SHA" --offline-bundle "$FILE_BUNDLE" >/dev/null; then
    fail_test '61-export-import-diff' 'export failed'
fi
python3 - "$FILE_OUT" "$FILE_SHA" "$FILE_BUNDLE" <<'PY'
import hashlib
import json
import pathlib
import sys
out = pathlib.Path(sys.argv[1]).read_bytes()
sidecar = pathlib.Path(sys.argv[2]).read_bytes()
assert sidecar == (hashlib.sha256(out).hexdigest() + "\n").encode()
assert out.endswith(b"\n")
bundle = json.loads(pathlib.Path(sys.argv[3]).read_text())
assert bundle["schema"] == "intent-bundle/v1"
assert bundle["manifest_checksum"] == hashlib.sha256(out).hexdigest()
assert "fixture" not in json.dumps(bundle)
PY

if ! output_import=$("$FILE_BINARY" import --input "$FILE_OUT" --checksum "$FILE_SHA" --json); then
    fail_test '61-export-import-diff' "import failed: $output_import"
fi
printf '%s\n' "$output_import" | python3 -c 'import json,sys; d=json.load(sys.stdin); assert d["schema"]=="intent-import/v1"; assert d["valid"] is True' \
    || fail_test '61-export-import-diff' 'import JSON has the wrong shape'
[ "$(cat "$FILE_OUT")" = "$(printf '%s' "$("$FILE_BINARY" import --input "$FILE_OUT" --checksum "$FILE_SHA")")" ] \
    || fail_test '61-export-import-diff' 'import stdout manifest differs from canonical input'

if ! output_import_out=$("$FILE_BINARY" import --input "$FILE_OUT" --checksum "$FILE_SHA" --output "$FILE_IMPORTED" --json); then
    fail_test '61-export-import-diff' "import to file failed: $output_import_out"
fi
printf '%s\n' "$output_import_out" | python3 -c 'import json,sys; d=json.load(sys.stdin); assert d["valid"] is True; assert d["schema"]=="intent-import/v1"' \
    || fail_test '61-export-import-diff' 'import output+json mixed raw manifest into stdout'
cmp -s "$FILE_OUT" "$FILE_IMPORTED" || fail_test '61-export-import-diff' 'imported manifest differs from exported'

python3 - "$FILE_OUT" "$FILE_SHA" "$DIRECTORY_TEST" <<'PY'
import pathlib, sys
out = pathlib.Path(sys.argv[1]).read_text()
sha = pathlib.Path(sys.argv[2]).read_text()
outdir = pathlib.Path(sys.argv[3])
(outdir / "tampered.json").write_text(out.replace("personal-laptop", "other-host"))
(outdir / "tampered.json.sha256").write_text(sha)
(outdir / "bad-sidecar.json").write_text(out)
(outdir / "bad-sidecar.json.sha256").write_text(sha.upper())
(outdir / "extra-sidecar.json").write_text(out)
(outdir / "extra-sidecar.json.sha256").write_text(sha + "x")
PY
for bad in tampered bad-sidecar extra-sidecar; do
    if "$FILE_BINARY" import --input "$DIRECTORY_TEST/$bad.json" --checksum "$DIRECTORY_TEST/$bad.json.sha256" --json >/dev/null 2>&1; then
        fail_test '61-export-import-diff' "$bad import was accepted"
    fi
done
if "$FILE_BINARY" import --input "$FILE_OUT" --checksum "$DIRECTORY_TEST/missing.sha256" --json >/dev/null 2>&1; then
    fail_test '61-export-import-diff' 'missing checksum bundle was accepted'
fi

mkdir -p "$DIRECTORY_TEST/xdg"
if ! XDG_CONFIG_HOME="$DIRECTORY_TEST/xdg" "$FILE_BINARY" export --manifest "$FILE_FIXTURE" >/dev/null; then
    fail_test '61-export-import-diff' 'default export failed'
fi
[ -f "$DIRECTORY_TEST/xdg/intent/intent.json" ] || fail_test '61-export-import-diff' 'default manifest path missing'
[ -f "$DIRECTORY_TEST/xdg/intent/intent.json.sha256" ] || fail_test '61-export-import-diff' 'default checksum path missing'
if XDG_CONFIG_HOME="$DIRECTORY_TEST/xdg" "$FILE_BINARY" export --manifest "$FILE_FIXTURE" >/dev/null 2>&1; then
    fail_test '61-export-import-diff' 'default export overwrote existing manifest'
fi

if ! output_clean=$(PATH="$DIRECTORY_SHIM:$PATH" "$FILE_BINARY" diff --manifest "$FILE_FIXTURE" --root "$DIRECTORY_ROOT" --today 2026-12-23 --json); then
    fail_test '61-export-import-diff' "clean diff failed: $output_clean"
fi
printf '%s\n' "$output_clean" | python3 -c 'import json,sys; d=json.load(sys.stdin); assert d["schema"]=="intent-diff/v1"; assert d["status"]=="clean"' \
    || fail_test '61-export-import-diff' 'clean diff output has the wrong shape'
rm -f "$DIRECTORY_SHIM/orcaslicer"
if output_drift=$(PATH="$DIRECTORY_SHIM:$PATH" "$FILE_BINARY" diff --manifest "$FILE_FIXTURE" --root "$DIRECTORY_ROOT" --today 2026-12-23 --json); then
    fail_test '61-export-import-diff' 'drift diff returned success'
fi
printf '%s\n' "$output_drift" | python3 -c 'import json,sys; d=json.load(sys.stdin); assert d["schema"]=="intent-diff/v1"; assert d["status"]=="drift"' \
    || fail_test '61-export-import-diff' 'drift diff output has the wrong shape'

FILE_TESTS="$DIRECTORY_BUILD/bin/export_tests"
[ -x "$FILE_TESTS" ] || fail_test '61-export-import-diff' 'export_tests binary was not built'
if ! output_tests=$("$FILE_TESTS" "$DIRECTORY_TEST" 2>&1); then
    printf '%s\n' "$output_tests" >&2
    fail_test '61-export-import-diff' 'export_tests failed'
fi

test_output_cleanup "$DIRECTORY_TEST"
echo '61-export-import-diff: ok'
exit 0
