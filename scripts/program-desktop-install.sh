#!/bin/sh
#
# program-desktop-install.sh: install the optional desktop application and its
# freedesktop.org launcher and icon without changing default file handlers.
#
# Usage: program-desktop-install.sh [BINARY]
#
# Environment:
#   PREFIX        install prefix for the binary (default: $HOME/.local)
#   XDG_DATA_HOME per-user data base for applications and icons
set -eu

DIRECTORY_SCRIPT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPOSITORY_ROOT=$(CDPATH= cd -- "$DIRECTORY_SCRIPT/.." && pwd)
PREFIX=${PREFIX:-$HOME/.local}
FILE_BINARY=${1:-"$REPOSITORY_ROOT/dataflow.out/build/bin/linux-engram-desktop"}
FILE_DESKTOP="$REPOSITORY_ROOT/sources/desktop/data/us.bannister.LinuxEngram.desktop"
FILE_ICON="$REPOSITORY_ROOT/sources/desktop/data/us.bannister.LinuxEngram.svg"
DATA_HOME=${XDG_DATA_HOME:-$PREFIX/share}

fail() {
    echo "program-desktop-install: $1" >&2
    exit 1
}

[ -x "$FILE_BINARY" ] || fail "desktop binary not found: $FILE_BINARY"
[ -f "$FILE_DESKTOP" ] || fail "desktop entry not found: $FILE_DESKTOP"
[ -f "$FILE_ICON" ] || fail "icon not found: $FILE_ICON"
if [ "$(basename "$DATA_HOME")" != "$(basename "$DATA_HOME")" ]; then
    fail 'invalid data directory'
fi

mkdir -p "$PREFIX/bin" "$DATA_HOME/applications" \
    "$DATA_HOME/icons/hicolor/scalable/apps"
FILE_TARGET="$PREFIX/bin/linux-engram-desktop"
FILE_TEMP="$FILE_TARGET.installing.$$"
cp "$FILE_BINARY" "$FILE_TEMP"
chmod 755 "$FILE_TEMP"
mv -f "$FILE_TEMP" "$FILE_TARGET"
cp "$FILE_DESKTOP" "$DATA_HOME/applications/us.bannister.LinuxEngram.desktop"
chmod 644 "$DATA_HOME/applications/us.bannister.LinuxEngram.desktop"
cp "$FILE_ICON" "$DATA_HOME/icons/hicolor/scalable/apps/us.bannister.LinuxEngram.svg"
chmod 644 "$DATA_HOME/icons/hicolor/scalable/apps/us.bannister.LinuxEngram.svg"

echo "program-desktop-install: installed $FILE_TARGET"
echo "program-desktop-install: installed $DATA_HOME/applications/us.bannister.LinuxEngram.desktop"
echo "program-desktop-install: installed $DATA_HOME/icons/hicolor/scalable/apps/us.bannister.LinuxEngram.svg"
exit 0
