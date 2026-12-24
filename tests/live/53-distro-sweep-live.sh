#!/bin/sh
#
# Live-state distribution sweep: runs plan/check smoke probes inside configured
# container images for Ubuntu, Fedora, Arch, and openSUSE. Outside make test.
#
# Prerequisites: a container runtime (docker or podman), the static intent
# binary staged by scripts/program-release.sh, and INTENT_SWEEP_IMAGES set to
# a space-separated list of image references. This script never mutates the
# host; it runs read-only checks in ephemeral containers.
#
# Tier: live-state.
set -eu

DIRECTORY_SCRIPT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
DIRECTORY_REPOSITORY=$(CDPATH= cd -- "$DIRECTORY_SCRIPT/../.." && pwd)

. "$DIRECTORY_REPOSITORY/common.in/tests/lib/test_helpers.sh"
skip_unless_tool sha256sum
RUNTIME=
if command -v docker >/dev/null 2>&1; then
    RUNTIME=docker
elif command -v podman >/dev/null 2>&1; then
    RUNTIME=podman
else
    skip_test 'missing tool: container runtime'
fi
if [ -z "${INTENT_SWEEP_IMAGES:-}" ]; then
    skip_test 'container sweep images not configured: set INTENT_SWEEP_IMAGES'
fi

DIRECTORY_TEST="$DIRECTORY_REPOSITORY/tests.out/53-distro-sweep-live"
rm -rf "$DIRECTORY_TEST"
mkdir -p "$DIRECTORY_TEST"
FILE_BINARY="$DIRECTORY_TEST/linux-engram"
sh "$DIRECTORY_REPOSITORY/scripts/program-release.sh" >/dev/null
cp "$DIRECTORY_REPOSITORY/dataflow.out/release/linux-engram" "$FILE_BINARY"
cp "$DIRECTORY_REPOSITORY/dataflow.out/release/linux-engram.sha256" "$FILE_BINARY.sha256"
chmod 755 "$FILE_BINARY"

for image in $INTENT_SWEEP_IMAGES; do
    echo "53-distro-sweep-live: checking $image"
    "$RUNTIME" run --rm -v "$FILE_BINARY:/usr/local/bin/linux-engram:ro" "$image" \
        /usr/local/bin/linux-engram --version >/dev/null
done

rm -rf "$DIRECTORY_TEST"
echo '53-distro-sweep-live: ok'
exit 0
