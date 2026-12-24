#!/bin/sh
#
# Secret-hygiene test: ignored secret filename patterns and no tracked secret
# files in the repository.
#
# Tier: tool-gated (git).
set -eu

DIRECTORY_SCRIPT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPOSITORY_ROOT=$(CDPATH= cd -- "$DIRECTORY_SCRIPT/.." && pwd)

. "$DIRECTORY_SCRIPT/lib/test_helpers.sh"
skip_unless_tool git

fail() {
    echo "62-secret-hygiene: $1" >&2
    exit 1
}

for sample in "intent-secrets.json" "nested/intent-secrets-local.json" "backup.secrets.json" "secrets/notes.json"; do
    git -C "$REPOSITORY_ROOT" check-ignore -q "$sample" \
        || fail "secret filename pattern is not ignored: $sample"
done

tracked_secrets=$(git -C "$REPOSITORY_ROOT" ls-files \
    | grep -E '(^|/)(intent-secrets[^/]*\.json|.*\.secrets\.json)$|^secrets/' || true)
if [ -n "$tracked_secrets" ]; then
    fail "tracked secret file(s): $tracked_secrets"
fi

grep -qF 'intent-secrets' "$REPOSITORY_ROOT/.gitignore" \
    || fail '.gitignore does not name the secret filename pattern'
echo '62-secret-hygiene: ok'
exit 0
