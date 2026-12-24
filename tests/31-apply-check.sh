#!/bin/sh
#
# Apply/check MVP test: clock-aware check and preflight, dry-run, real apply
# with command shims, report paths/modes, symlink refusal, resume, and tampered
# report refusal.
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
FILE_SECRETS="$DIRECTORY_TEST/secrets.json"
FILE_LOG="$DIRECTORY_TEST/apply.log"
mkdir -p "$DIRECTORY_SHIM" "$DIRECTORY_ROOT/etc" "$DIRECTORY_ROOT/proc"

if ! output_build=$(sh "$REPOSITORY_ROOT/scripts/program-build.sh" "$DIRECTORY_BUILD" 2>&1); then
    printf '%s\n' "$output_build" >&2
    fail_test '31-apply-check' 'program build failed'
fi

printf '%s\n' 'cryptroot /dev/test none luks' > "$DIRECTORY_ROOT/etc/crypttab"
printf '%s\n' 'MemTotal:       16384 kB' > "$DIRECTORY_ROOT/proc/meminfo"
printf '%s\n' 'ID=ubuntu' > "$DIRECTORY_ROOT/etc/os-release"
printf '%s\n' '{"schema":"intent-secrets/v1","values":{"github_token":"fixture-token"}}' > "$FILE_SECRETS"
chmod 600 "$FILE_SECRETS"

for tool_name in cc cmake gtk4-demo code nvim freecad orcaslicer; do
    printf '#!/bin/sh\nexit 0\n' > "$DIRECTORY_SHIM/$tool_name"
    chmod 755 "$DIRECTORY_SHIM/$tool_name"
done
for tool_name in dpkg-query rpm; do
    printf '#!/bin/sh\nexit 1\n' > "$DIRECTORY_SHIM/$tool_name"
    chmod 755 "$DIRECTORY_SHIM/$tool_name"
done
cat > "$DIRECTORY_SHIM/apt-get" <<'EOF'
#!/bin/sh
if [ -n "${TEST_COUNT_FILE:-}" ]; then
    count=0
    [ ! -f "$TEST_COUNT_FILE" ] || count=$(cat "$TEST_COUNT_FILE")
    count=$((count + 1))
    printf '%s\n' "$count" > "$TEST_COUNT_FILE"
    if [ -n "${TEST_KILL_AT:-}" ] && [ "$count" -eq "$TEST_KILL_AT" ]; then
        kill -TERM "$PPID" 2>/dev/null || true
        sleep 0.2
        exit 0
    fi
    if [ -n "${TEST_FAIL_AT:-}" ] && [ "$count" -eq "$TEST_FAIL_AT" ]; then
        exit 1
    fi
fi
if [ -n "${TEST_FAIL_ONCE_FILE:-}" ] && [ -f "$TEST_FAIL_ONCE_FILE" ]; then
    rm -f "$TEST_FAIL_ONCE_FILE"
    exit 1
fi
[ -z "${TEST_LOG:-}" ] || printf 'apt-get %s\n' "$*" >> "$TEST_LOG"
exit 0
EOF
cat > "$DIRECTORY_SHIM/dnf" <<'EOF'
#!/bin/sh
[ -z "${TEST_LOG:-}" ] || printf 'dnf %s\n' "$*" >> "$TEST_LOG"
exit 0
EOF
cat > "$DIRECTORY_SHIM/systemctl" <<'EOF'
#!/bin/sh
[ -z "${TEST_LOG:-}" ] || printf 'systemctl %s\n' "$*" >> "$TEST_LOG"
exit 0
EOF
chmod 755 "$DIRECTORY_SHIM/apt-get" "$DIRECTORY_SHIM/dnf" "$DIRECTORY_SHIM/systemctl"

if ! output_check=$(PATH="$DIRECTORY_SHIM:$PATH" "$FILE_BINARY" check --manifest "$FILE_FIXTURE" --root "$DIRECTORY_ROOT" --today 2026-12-23 --json); then
    fail_test '31-apply-check' "check failed: $output_check"
fi
printf '%s\n' "$output_check" | python3 -c '
import json, sys
d = json.load(sys.stdin)
assert d["schema"] == "intent-check/v1"
assert d["status"] == "PASS"
assert all(c["status"] == "PASS" for c in d["constraints"])
' || fail_test '31-apply-check' 'check output has the wrong shape'

FILE_LOG_DRY_RUN="$DIRECTORY_TEST/dry-run.log"
if ! output_dry=$(TEST_LOG="$FILE_LOG_DRY_RUN" PATH="$DIRECTORY_SHIM:$PATH" "$FILE_BINARY" apply --manifest "$FILE_FIXTURE" --distro ubuntu --root "$DIRECTORY_ROOT" --today 2026-12-23 --secrets-file "$FILE_SECRETS" --dry-run --json); then
    fail_test '31-apply-check' "dry-run failed: $output_dry"
fi
if [ -e "$FILE_LOG_DRY_RUN" ] && [ -s "$FILE_LOG_DRY_RUN" ]; then
    fail_test '31-apply-check' 'dry-run executed a command'
fi
[ ! -e "$FILE_LOG" ] || fail_test '31-apply-check' 'dry-run executed a command'
printf '%s\n' "$output_dry" | python3 -c 'import json,sys; d=json.load(sys.stdin); assert d["schema"]=="intent-report/v1"; assert d["mode"]=="dry-run"; assert len(d["actions"])==4' \
    || fail_test '31-apply-check' 'dry-run output has the wrong shape'

printf '%s\n' "$output_dry" > "$DIRECTORY_TEST/dry-run-report.json"
cp "$DIRECTORY_TEST/dry-run-report.json" "$DIRECTORY_TEST/dry-run-report.original"
if output_resume_dry=$(PATH="$DIRECTORY_SHIM:$PATH" "$FILE_BINARY" apply --manifest "$FILE_FIXTURE" --distro ubuntu --root "$DIRECTORY_ROOT" --today 2026-12-23 --secrets-file "$FILE_SECRETS" --resume "$DIRECTORY_TEST/dry-run-report.json" --json 2>&1); then
    fail_test '31-apply-check' 'resume accepted a dry-run report'
fi
printf '%s\n' "$output_resume_dry" | grep -qi 'mode' \
    || fail_test '31-apply-check' 'resume rejection did not identify the invalid mode'
cmp -s "$DIRECTORY_TEST/dry-run-report.json" "$DIRECTORY_TEST/dry-run-report.original" \
    || fail_test '31-apply-check' 'resume modified the rejected dry-run report'

python3 - "$DIRECTORY_TEST/dry-run-report.json" "$DIRECTORY_TEST" <<'PY'
import json
import pathlib
import sys
source = pathlib.Path(sys.argv[1])
outdir = pathlib.Path(sys.argv[2])
data = json.loads(source.read_text())
missing = json.loads(json.dumps(data))
del missing["mode"]
(outdir / "missing-mode-report.json").write_text(json.dumps(missing))
unknown = json.loads(json.dumps(data))
unknown["mode"] = "preview"
(outdir / "unknown-mode-report.json").write_text(json.dumps(unknown))
PY
for report_name in missing-mode-report.json unknown-mode-report.json; do
    cp "$DIRECTORY_TEST/$report_name" "$DIRECTORY_TEST/$report_name.original"
    if PATH="$DIRECTORY_SHIM:$PATH" "$FILE_BINARY" apply --manifest "$FILE_FIXTURE" --distro ubuntu --root "$DIRECTORY_ROOT" --today 2026-12-23 --secrets-file "$FILE_SECRETS" --resume "$DIRECTORY_TEST/$report_name" --json >/dev/null 2>"$DIRECTORY_TEST/$report_name.err"; then
        fail_test '31-apply-check' "resume accepted a report with invalid mode: $report_name"
    fi
    grep -qi 'mode' "$DIRECTORY_TEST/$report_name.err" \
        || fail_test '31-apply-check' "resume rejection did not identify mode for $report_name"
    cmp -s "$DIRECTORY_TEST/$report_name" "$DIRECTORY_TEST/$report_name.original" \
        || fail_test '31-apply-check' "resume modified rejected report: $report_name"
done

printf '%s\n' 'not a directory' > "$DIRECTORY_TEST/unwritable-report-parent"
FILE_LOG_UNWRITABLE="$DIRECTORY_TEST/unwritable.log"
if TEST_LOG="$FILE_LOG_UNWRITABLE" PATH="$DIRECTORY_SHIM:$PATH" "$FILE_BINARY" apply --manifest "$FILE_FIXTURE" --distro ubuntu --root "$DIRECTORY_ROOT" --today 2026-12-23 --secrets-file "$FILE_SECRETS" --yes --report "$DIRECTORY_TEST/unwritable-report-parent/report.json" --json >/dev/null 2>&1; then
    fail_test '31-apply-check' 'unwritable report destination was accepted'
fi
[ ! -e "$FILE_LOG_UNWRITABLE" ] || fail_test '31-apply-check' 'apply changed state before verifying the report destination'

python3 - "$FILE_FIXTURE" "$DIRECTORY_TEST" <<'PY'
import json
import pathlib
import sys
fixture = pathlib.Path(sys.argv[1])
outdir = pathlib.Path(sys.argv[2])
data = json.loads(fixture.read_text())
expired = json.loads(json.dumps(data))
expired["attestations"][0]["expires"] = "2026-12-24"
(outdir / "expired.json").write_text(json.dumps(expired))
warn = json.loads(json.dumps(data))
warn["attestations"][0]["expires"] = "2027-01-01"
(outdir / "warn.json").write_text(json.dumps(warn))
PY

if PATH="$DIRECTORY_SHIM:$PATH" "$FILE_BINARY" check --manifest "$DIRECTORY_TEST/expired.json" --root "$DIRECTORY_ROOT" --today 2027-01-01 --json >/dev/null 2>&1; then
    fail_test '31-apply-check' 'expired attestation passed check'
fi
if PATH="$DIRECTORY_SHIM:$PATH" "$FILE_BINARY" plan --manifest "$DIRECTORY_TEST/expired.json" --distro ubuntu --root "$DIRECTORY_ROOT" --today 2027-01-01 --json >/dev/null 2>&1; then
    fail_test '31-apply-check' 'expired attestation passed plan preflight'
fi
if PATH="$DIRECTORY_SHIM:$PATH" "$FILE_BINARY" apply --manifest "$DIRECTORY_TEST/expired.json" --distro ubuntu --root "$DIRECTORY_ROOT" --today 2027-01-01 --secrets-file "$FILE_SECRETS" --dry-run --json >/dev/null 2>&1; then
    fail_test '31-apply-check' 'expired attestation passed apply dry-run preflight'
fi
if ! output_warn=$(PATH="$DIRECTORY_SHIM:$PATH" "$FILE_BINARY" check --manifest "$DIRECTORY_TEST/warn.json" --root "$DIRECTORY_ROOT" --today 2026-12-25 --json); then
    fail_test '31-apply-check' 'attestation in warn window was refused'
fi
printf '%s\n' "$output_warn" | python3 -c 'import json,sys; d=json.load(sys.stdin); assert d["status"]=="WARN"' \
    || fail_test '31-apply-check' 'warn status missing'
if ! "$FILE_BINARY" validate --manifest "$DIRECTORY_TEST/expired.json" --json >/dev/null; then
    fail_test '31-apply-check' 'validate rejected a structurally valid expired attestation'
fi

FILE_PLAN="$DIRECTORY_TEST/plan.json"
if ! output_plan=$(PATH="$DIRECTORY_SHIM:$PATH" "$FILE_BINARY" plan --manifest "$FILE_FIXTURE" --distro ubuntu --root "$DIRECTORY_ROOT" --today 2026-12-23 --json); then
    fail_test '31-apply-check' "plan failed: $output_plan"
fi
printf '%s\n' "$output_plan" > "$FILE_PLAN"
python3 - "$FILE_PLAN" "$DIRECTORY_TEST/tampered-plan.json" <<'PY'
import json
import sys
data = json.load(open(sys.argv[1]))
data["actions"][0]["target"] = "tampered-package"
open(sys.argv[2], "w").write(json.dumps(data))
PY
FILE_LOG_TAMPERED="$DIRECTORY_TEST/tampered-plan.log"
if TEST_LOG="$FILE_LOG_TAMPERED" PATH="$DIRECTORY_SHIM:$PATH" "$FILE_BINARY" apply --manifest "$FILE_FIXTURE" --plan "$DIRECTORY_TEST/tampered-plan.json" --distro ubuntu --root "$DIRECTORY_ROOT" --today 2026-12-23 --secrets-file "$FILE_SECRETS" --yes --report "$DIRECTORY_TEST/tampered-plan-report.json" --json >/dev/null 2>&1; then
    fail_test '31-apply-check' 'tampered reviewed plan was accepted'
fi
[ ! -e "$FILE_LOG_TAMPERED" ] || fail_test '31-apply-check' 'tampered reviewed plan changed state'

if ! output_report=$(TEST_LOG="$FILE_LOG" PATH="$DIRECTORY_SHIM:$PATH" "$FILE_BINARY" apply --manifest "$FILE_FIXTURE" --plan "$FILE_PLAN" --distro ubuntu --root "$DIRECTORY_ROOT" --today 2026-12-23 --secrets-file "$FILE_SECRETS" --yes --report "$DIRECTORY_TEST/report.json" --json); then
    fail_test '31-apply-check' "apply failed: $output_report"
fi
[ "$(stat -c %a "$DIRECTORY_TEST/report.json")" = 600 ] || fail_test '31-apply-check' 'report file mode is not 0600'
python3 - "$DIRECTORY_TEST/report.json" <<'PY'
import json, sys
d = json.load(open(sys.argv[1]))
assert d["schema"] == "intent-report/v1"
assert d["mode"] == "apply"
assert d["status"] == "success"
assert len(d["completed_action_ids"]) == 4
assert d["pending_action_ids"] == []
assert d["failed_actions"] == []
assert d["post_apply_check"]["status"] == "PASS"
assert d["post_apply_check"]["failures"] == []
assert "fixture-token" not in json.dumps(d)
PY
[ -s "$FILE_LOG" ] || fail_test '31-apply-check' 'apply did not invoke package command shims'
grep -q 'apt-get' "$FILE_LOG" \
    || fail_test '31-apply-check' 'confirmed apply did not invoke the expected package command'
grep -q 'install' "$FILE_LOG" \
    || fail_test '31-apply-check' 'confirmed apply did not invoke the expected package install'

python3 - "$FILE_FIXTURE" "$DIRECTORY_TEST/post-check-manifest.json" <<'PY'
import json
import sys
data = json.load(open(sys.argv[1]))
data["intents"][0]["abilities"][0]["checks"][0]["name"] = "intent-no-such-binary"
open(sys.argv[2], "w").write(json.dumps(data))
PY
FILE_LOG_POST="$DIRECTORY_TEST/post-check.log"
if output_postfail=$(TEST_LOG="$FILE_LOG_POST" PATH="$DIRECTORY_SHIM:$PATH" "$FILE_BINARY" apply --manifest "$DIRECTORY_TEST/post-check-manifest.json" --distro ubuntu --root "$DIRECTORY_ROOT" --today 2026-12-23 --secrets-file "$FILE_SECRETS" --yes --report "$DIRECTORY_TEST/post-check.json" --json 2>&1); then
    fail_test '31-apply-check' 'failed post-apply check returned success'
fi
python3 - "$DIRECTORY_TEST/post-check.json" <<'PY'
import json, sys
d = json.load(open(sys.argv[1]))
assert d["status"] == "failed"
assert d["post_apply_check"]["status"] == "FAIL"
assert any("build-c-cpp" in failure for failure in d["post_apply_check"]["failures"])
PY

mkdir -p "$DIRECTORY_TEST/state"
if ! TEST_LOG="$FILE_LOG" PATH="$DIRECTORY_SHIM:$PATH" XDG_STATE_HOME="$DIRECTORY_TEST/state" "$FILE_BINARY" apply --manifest "$FILE_FIXTURE" --distro ubuntu --root "$DIRECTORY_ROOT" --today 2026-12-23 --secrets-file "$FILE_SECRETS" --yes --json >/dev/null; then
    fail_test '31-apply-check' 'default report apply failed'
fi
[ "$(stat -c %a "$DIRECTORY_TEST/state/intent/reports")" = 700 ] || fail_test '31-apply-check' 'default report directory mode is not 0700'
find "$DIRECTORY_TEST/state/intent/reports" -type f -name '*.json' | grep -q . \
    || fail_test '31-apply-check' 'default report file was not written'
find "$DIRECTORY_TEST/state/intent/reports" -type f -name '*.json' -exec sh -c '[ "$(stat -c %a "$1")" = 600 ]' _ {} \; \
    || fail_test '31-apply-check' 'default report file mode is not 0600'

ln -s "$DIRECTORY_TEST/symlink-target.json" "$DIRECTORY_TEST/link-report.json"
if PATH="$DIRECTORY_SHIM:$PATH" "$FILE_BINARY" apply --manifest "$FILE_FIXTURE" --distro ubuntu --root "$DIRECTORY_ROOT" --today 2026-12-23 --secrets-file "$FILE_SECRETS" --yes --report "$DIRECTORY_TEST/link-report.json" --json >/dev/null 2>&1; then
    fail_test '31-apply-check' 'symlink report target was accepted'
fi
[ ! -e "$DIRECTORY_TEST/symlink-target.json" ] || fail_test '31-apply-check' 'symlink report target was written'

printf '%s\n' 'fail' > "$DIRECTORY_TEST/fail-once"
if output_partial=$(TEST_FAIL_ONCE_FILE="$DIRECTORY_TEST/fail-once" TEST_LOG="$FILE_LOG" PATH="$DIRECTORY_SHIM:$PATH" "$FILE_BINARY" apply --manifest "$FILE_FIXTURE" --distro ubuntu --root "$DIRECTORY_ROOT" --today 2026-12-23 --secrets-file "$FILE_SECRETS" --yes --report "$DIRECTORY_TEST/resume.json" --json 2>&1); then
    fail_test '31-apply-check' 'injected failure returned success'
fi
python3 - "$DIRECTORY_TEST/resume.json" <<'PY'
import json, sys
d = json.load(open(sys.argv[1]))
assert d["status"] == "failed"
assert len(d["failed_actions"]) == 1
assert len(d["completed_action_ids"]) == 0
assert len(d["pending_action_ids"]) == 3
PY

if ! output_resume=$(TEST_LOG="$FILE_LOG" PATH="$DIRECTORY_SHIM:$PATH" "$FILE_BINARY" apply --manifest "$FILE_FIXTURE" --distro ubuntu --root "$DIRECTORY_ROOT" --today 2026-12-23 --secrets-file "$FILE_SECRETS" --resume "$DIRECTORY_TEST/resume.json" --json); then
    fail_test '31-apply-check' "resume failed: $output_resume"
fi
python3 - "$DIRECTORY_TEST/resume.json" <<'PY'
import json, sys
d = json.load(open(sys.argv[1]))
assert d["status"] == "success"
assert len(d["completed_action_ids"]) == 4
assert d["pending_action_ids"] == []
assert d["failed_actions"] == []
PY

FILE_LOG_PROGRESS="$DIRECTORY_TEST/progress.log"
FILE_LOG_PROGRESS_RESUME="$DIRECTORY_TEST/progress-resume.log"
printf '0\n' > "$DIRECTORY_TEST/progress-count"
if output_progress=$(TEST_COUNT_FILE="$DIRECTORY_TEST/progress-count" TEST_FAIL_AT=2 TEST_LOG="$FILE_LOG_PROGRESS" PATH="$DIRECTORY_SHIM:$PATH" "$FILE_BINARY" apply --manifest "$FILE_FIXTURE" --distro ubuntu --root "$DIRECTORY_ROOT" --today 2026-12-23 --secrets-file "$FILE_SECRETS" --yes --report "$DIRECTORY_TEST/progress.json" --json 2>&1); then
    fail_test '31-apply-check' 'partial second-action failure returned success'
fi
python3 - "$DIRECTORY_TEST/progress.json" <<'PY'
import json, sys
d = json.load(open(sys.argv[1]))
assert d["status"] == "failed"
assert len(d["completed_action_ids"]) == 1
assert len(d["failed_actions"]) == 1
assert len(d["pending_action_ids"]) == 2
PY
[ "$(wc -l < "$FILE_LOG_PROGRESS")" -eq 1 ] \
    || fail_test '31-apply-check' 'first action did not stop before the failed action'
completed_target=$(python3 - "$DIRECTORY_TEST/progress.json" <<'PY'
import json, sys
d = json.load(open(sys.argv[1]))
completed = set(d["completed_action_ids"])
for action in d["actions"]:
    if action["id"] in completed:
        print(action["target"])
        break
PY
)
if ! TEST_LOG="$FILE_LOG_PROGRESS_RESUME" PATH="$DIRECTORY_SHIM:$PATH" "$FILE_BINARY" apply --manifest "$FILE_FIXTURE" --distro ubuntu --root "$DIRECTORY_ROOT" --today 2026-12-23 --secrets-file "$FILE_SECRETS" --resume "$DIRECTORY_TEST/progress.json" --json >/dev/null; then
    fail_test '31-apply-check' 'resume from saved progress failed'
fi
[ "$(wc -l < "$FILE_LOG_PROGRESS_RESUME")" -eq 3 ] \
    || fail_test '31-apply-check' 'resume did not run only unfinished actions'
if grep -qF -- "$completed_target" "$FILE_LOG_PROGRESS_RESUME"; then
    fail_test '31-apply-check' 'resume reran a previously completed action'
fi

rm -f "$DIRECTORY_TEST/interrupt-count"
if output_interrupt=$(TEST_COUNT_FILE="$DIRECTORY_TEST/interrupt-count" TEST_KILL_AT=2 TEST_LOG="$DIRECTORY_TEST/interrupt.log" PATH="$DIRECTORY_SHIM:$PATH" "$FILE_BINARY" apply --manifest "$FILE_FIXTURE" --distro ubuntu --root "$DIRECTORY_ROOT" --today 2026-12-23 --secrets-file "$FILE_SECRETS" --yes --report "$DIRECTORY_TEST/interrupted.json" --json 2>&1); then
    fail_test '31-apply-check' 'interrupted apply returned success'
fi
python3 - "$DIRECTORY_TEST/interrupted.json" <<'PY'
import json, sys
d = json.load(open(sys.argv[1]))
assert len(d["completed_action_ids"]) == 1
assert d.get("in_progress_action_id")
PY
if output_review=$(PATH="$DIRECTORY_SHIM:$PATH" "$FILE_BINARY" apply --manifest "$FILE_FIXTURE" --distro ubuntu --root "$DIRECTORY_ROOT" --today 2026-12-23 --secrets-file "$FILE_SECRETS" --resume "$DIRECTORY_TEST/interrupted.json" --json 2>&1); then
    fail_test '31-apply-check' 'resume accepted an interrupted in-progress action'
fi
printf '%s\n' "$output_review" | grep -qi 'review' \
    || fail_test '31-apply-check' 'interrupted action refusal did not require review'

python3 - "$DIRECTORY_TEST/resume.json" <<'PY'
import json, sys
p = sys.argv[1]
d = json.load(open(p))
d["plan_digest"] = "deadbeef"
open(p, "w").write(json.dumps(d))
PY
if PATH="$DIRECTORY_SHIM:$PATH" "$FILE_BINARY" apply --manifest "$FILE_FIXTURE" --distro ubuntu --root "$DIRECTORY_ROOT" --today 2026-12-23 --secrets-file "$FILE_SECRETS" --resume "$DIRECTORY_TEST/resume.json" --json >/dev/null 2>&1; then
    fail_test '31-apply-check' 'tampered resume report was accepted'
fi

test_output_cleanup "$DIRECTORY_TEST"
echo '31-apply-check: ok'
exit 0
