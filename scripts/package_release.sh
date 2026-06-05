#!/bin/sh
set -eu

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD_DIR="$ROOT/build-release"
DIST_DIR="$ROOT/dist"
STAGE_DIR="$DIST_DIR/Tiny Keys"
APP_NAME="Tiny Keys.app"
APP_PATH="$BUILD_DIR/TinyKeys_artefacts/Release/$APP_NAME"
export COPYFILE_DISABLE=1

find_cmake() {
    if [ -n "${CMAKE:-}" ] && [ -x "$CMAKE" ]; then
        printf '%s\n' "$CMAKE"
        return
    fi

    if command -v cmake >/dev/null 2>&1; then
        command -v cmake
        return
    fi

    if [ -x "$HOME/Library/Python/3.12/bin/cmake" ]; then
        printf '%s\n' "$HOME/Library/Python/3.12/bin/cmake"
        return
    fi

    if [ -x "$HOME/.local/bin/cmake" ]; then
        printf '%s\n' "$HOME/.local/bin/cmake"
        return
    fi

    printf '%s\n' "cmake not found. Install with: python3 -m pip install --user cmake" >&2
    exit 1
}

CMAKE_BIN="$(find_cmake)"

"$CMAKE_BIN" -S "$ROOT" -B "$BUILD_DIR" -G Xcode
"$CMAKE_BIN" --build "$BUILD_DIR" --config Release --target TinyKeys

if [ ! -d "$APP_PATH" ]; then
    printf '%s\n' "Built app missing: $APP_PATH" >&2
    exit 1
fi

rm -rf "$DIST_DIR"
mkdir -p "$STAGE_DIR"

ditto "$APP_PATH" "$STAGE_DIR/$APP_NAME"
ln -s /Applications "$STAGE_DIR/Applications"
cp "$ROOT/packaging/install-readme.txt" "$STAGE_DIR/README-FIRST.txt"

codesign --force --deep --sign - "$STAGE_DIR/$APP_NAME"
find "$STAGE_DIR" -name '._*' -delete

(
    cd "$STAGE_DIR"
    zip -qry "$DIST_DIR/TinyKeys-macOS-app.zip" "$APP_NAME" -x '*/._*'
)

hdiutil create \
    -volname "Tiny Keys" \
    -srcfolder "$STAGE_DIR" \
    -ov \
    -format UDZO \
    "$DIST_DIR/TinyKeys-macOS.dmg" >/dev/null

printf '%s\n' "Built:"
printf '%s\n' "  $DIST_DIR/TinyKeys-macOS.dmg"
printf '%s\n' "  $DIST_DIR/TinyKeys-macOS-app.zip"
