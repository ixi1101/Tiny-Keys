#!/bin/sh
set -eu

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SETTINGS_DIR="$HOME/Library/Application Support/Tiny Keys"
DIST_DIR="$ROOT/dist"
STAMP="$(date +%Y%m%d-%H%M%S)"
OUT="$DIST_DIR/TinyKeys-user-settings-$STAMP.zip"
export COPYFILE_DISABLE=1

if [ ! -d "$SETTINGS_DIR" ]; then
    printf '%s\n' "No Tiny Keys settings folder found: $SETTINGS_DIR" >&2
    exit 1
fi

mkdir -p "$DIST_DIR"

(
    cd "$HOME/Library/Application Support"
    ditto -c -k --keepParent "Tiny Keys" "$OUT"
)

printf '%s\n' "Built:"
printf '%s\n' "  $OUT"
