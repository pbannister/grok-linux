#!/bin/sh
#
# Stabilization test: frozen v0 documentation, timer example, and support
# matrix presence.
#
# Tier: portable.
set -eu

DIRECTORY_SCRIPT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPOSITORY_ROOT=$(CDPATH= cd -- "$DIRECTORY_SCRIPT/.." && pwd)

fail() {
    echo "64-stabilization: $1" >&2
    exit 1
}

FILE_DOC="$REPOSITORY_ROOT/documents/11-intent-v0-freeze-and-support.md"
FILE_SERVICE="$REPOSITORY_ROOT/scripts/intent-check-timer.service"
FILE_TIMER="$REPOSITORY_ROOT/scripts/intent-check-timer.timer"

[ -f "$FILE_DOC" ] || fail 'missing v0 freeze and support document'
grep -qF 'intent/v0' "$FILE_DOC" || fail 'document does not name intent/v0'
grep -qF 'Migration Notes' "$FILE_DOC" || fail 'document has no migration notes'
grep -qF 'Known Limitations' "$FILE_DOC" || fail 'document has no limitations'
[ -f "$FILE_SERVICE" ] || fail 'missing linux-engram check timer service example'
[ -f "$FILE_TIMER" ] || fail 'missing linux-engram check timer example'
grep -qF 'linux-engram check' "$FILE_SERVICE" || fail 'timer service does not run linux-engram check'
grep -qF -- '--json' "$FILE_SERVICE" || fail 'timer service does not emit JSON'
if grep -qF 'linux-engram apply' "$FILE_SERVICE"; then
    fail 'timer service must remain read-only'
fi
grep -qF 'OnCalendar=daily' "$FILE_TIMER" || fail 'timer has no daily schedule'
echo '64-stabilization: ok'
exit 0
