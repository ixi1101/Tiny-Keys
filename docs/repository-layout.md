# Repository Layout

Tiny Keys keeps runtime code, tests, docs, packaging, and generated output in
separate top-level folders.

## Top-Level Folders

- `src/` - shipped app and library code.
- `tests/` - unit-test entry points.
- `docs/` - architecture and maintainer documentation.
- `resources/` - checked-in images and app icon assets.
- `packaging/` - macOS bundle metadata and release package text.
- `scripts/` - developer and release automation.
- `cmake/` - CMake helper files.
- `external/` - vendored third-party dependencies.
- `build/`, `build-release/`, `dist/` - generated local output, ignored by Git.

## Source Modules

- `src/App/` - JUCE app lifetime, menu-bar UI, windows, and macOS integration.
- `src/Engine/` - audio, MIDI, plugin hosting, engine modes, panic, and realtime queues.
- `src/Storage/` - persisted app settings and plugin state.
- `src/Main.cpp` - JUCE application entry point.

## Build Files

- `CMakeLists.txt` - target definitions and public compile/link settings.
- `cmake/TinyKeysSources.cmake` - grouped source lists and path constants.
- `packaging/macos/Info.plist` - macOS bundle metadata for the menu-bar app.

## Maintenance Rules

- Add app UI behavior under `src/App/`.
- Add audio, MIDI, plugin, or mode behavior under `src/Engine/`.
- Add persistence behavior under `src/Storage/`.
- Add new tests under `tests/`.
- Keep generated files out of source folders.
