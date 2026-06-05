# Tiny Keys Architecture

Tiny Keys is a macOS menu-bar VST3 instrument host. It is built for one job:
route one MIDI input into one VST3 instrument and play one stereo audio output.
It is not a DAW, mixer, recorder, sequencer, scanner, AU host, or multi-plugin host.

## Build Shape

- Repo: `/Users/Hum/Documents/GitHub/TinyKeys`
- Framework: JUCE `8.0.13` in `external/JUCE`
- Build system: CMake with Xcode generator
- App type: unsigned macOS app bundle
- Bundle id: `com.tinykeys.TinyKeys`
- Menu-bar behavior: `LSUIElement=true`
- Minimum macOS target: latest-only target from `CMakeLists.txt`
- Plugin support: VST3 only through `JUCE_PLUGINHOST_VST3=1`

The app links JUCE modules through CMake. `packaging/macos/Info.plist` defines the bundle
metadata that JUCE does not generate by default for this menu-bar-only app.

## Main Modules

`src/App/TinyKeysApplication.cpp`

Owns the application lifetime. It creates `TinyKeysEngine`, starts it, creates
the menu-bar controller, opens and closes auxiliary windows, and shuts the
engine down before process exit.

`src/App/MenuBarController.mm`

Owns the native macOS `NSStatusItem` and `NSMenu`. It observes engine settings
and status snapshots, then rebuilds menu text when state changes. Commands call
engine methods for mode changes, panic, plugin editor, settings, and quit.

`src/App/SettingsWindow.cpp`

Human-facing configuration UI. It chooses the VST3 path, MIDI input, audio
output, sample rate, buffer size, default launch mode, and
`releaseAudioInSoftStandby`.

`src/App/PluginEditorWindow.cpp`

Hosts the selected plugin editor if the plugin provides one. Otherwise it opens
a JUCE generic editor.

`src/App/LaunchAtLogin.cpp`

Installs or removes a per-user LaunchAgent at
`~/Library/LaunchAgents/com.tinykeys.TinyKeys.plist`. This is used instead of
`SMAppService` so the unsigned development build can still be launched at user
login.

`src/Engine/TinyKeysEngine.cpp`

Core runtime owner. It owns audio device state, MIDI input state, plugin loading,
plugin preparation, realtime processing, engine transitions, panic, settings
persistence, and status notifications.

`src/Engine/MidiEventQueue.h`

Preallocated bounded MIDI queue between the MIDI callback and audio callback.
It stores fixed 3-byte short MIDI packets. Long messages, including SysEx, are
not queued.

`src/Engine/Panic.cpp`

Builds the fixed panic sequence used by standby, shutdown, and the Panic menu
command.

`src/Storage/AppSettings.cpp`

Persists app settings and plugin state under:

- `~/Library/Application Support/Tiny Keys/settings.xml`
- `~/Library/Application Support/Tiny Keys/plugin-state.bin`

## Runtime Data Flow

1. User picks a VST3, MIDI input, audio output, sample rate, and buffer size.
2. `TinyKeysEngine` stores those choices in `AppSettingsStore`.
3. In `Active`, JUCE opens the audio output and prepares the plugin.
4. JUCE opens the selected MIDI input.
5. The MIDI callback converts each short MIDI message into a `MidiPacket`.
6. `MidiEventQueue` pushes the packet without allocation or file IO.
7. The audio callback drains queued packets into a preallocated `juce::MidiBuffer`.
8. The plugin processes one audio block.
9. Tiny Keys copies the plugin output into the stereo device output buffers.

The audio callback never scans plugins, opens files, updates UI, blocks on
locks, or allocates by design. Buffers are prepared before audio starts.

## Engine Modes

`Active`

- Audio output is open.
- Plugin is loaded and prepared.
- MIDI input is open.
- Incoming MIDI routes to the VST3 instrument.

`SoftStandby`

- Sends panic.
- Flushes queued MIDI.
- Closes the MIDI input so another app can claim it.
- Keeps plugin loaded.
- Keeps audio open unless `releaseAudioInSoftStandby=true`.
- Saves plugin state when possible.

`FullStandby`

- Sends panic.
- Flushes queued MIDI.
- Closes MIDI input.
- Stops and releases audio output.
- Keeps plugin selection and saved plugin state.

`Disabled`

- Closes unsafe runtime resources.
- Keeps settings.
- Used when no selected plugin exists or the user intentionally disables the
  engine.

`Error`

- Closes unsafe runtime resources.
- Keeps settings and plugin state when possible.
- Surfaces the failure in menu and settings UI instead of crashing.

## Plugin Loading

Tiny Keys loads only the selected VST3 path. It does not scan the whole system.

When a path is selected, JUCE probes that file or bundle. If multiple plugin
descriptions are found, Tiny Keys chooses the first instrument. If no instrument
description exists but descriptions were found, it chooses the first one.

Plugin state is restored only when a selected plugin can be loaded. State is
saved on shutdown, standby, plugin replacement, and unsafe-resource teardown
when the plugin instance is still valid.

## Audio Device Handling

`juce::AudioDeviceManager` owns the selected output device. Tiny Keys asks for:

- zero audio inputs
- two audio outputs
- selected sample rate
- selected buffer size
- selected output device when available

If the selected output or exact format cannot open, Tiny Keys falls back toward
the default output and device-supported format. The settings snapshot reports
the actual device, sample rate, and buffer size after opening.

## MIDI Device Handling

The selected MIDI input is opened only in `Active`.

If no MIDI input is selected and available devices exist, Tiny Keys picks the
first available input. If the selected MIDI input is missing, the engine remains
usable and reports that status. While active, MIDI device-list changes close a
stale input handle after removal and reopen the selected input when it returns.
If the OS gives the reconnected device a new identifier, Tiny Keys repairs the
selection only when the saved device name has one unambiguous match. Standby
modes call `stop()` and release the `juce::MidiInput` instance.

## Realtime Safety

Realtime constraints:

- no allocation in the audio callback
- no file IO in the audio callback
- no plugin scanning in the audio callback
- no UI calls in the audio callback
- no blocking locks in the audio callback
- no MIDI device open or close in the audio callback

Implementation support:

- `renderBuffer` is allocated before callback use.
- `audioMidiBuffer.ensureSize(...)` reserves MIDI storage before callback use.
- `MidiEventQueue` has fixed capacity.
- Queue overflow increments an atomic dropped-message counter.
- Long MIDI messages are dropped instead of dynamically allocating.

## Panic Sequence

Panic emits exactly `2096` MIDI messages:

- CC 64 value 0 on all 16 channels
- CC 123 value 0 on all 16 channels
- CC 120 value 0 on all 16 channels
- Note Off 0 through 127 on all 16 channels

In `Active`, panic packets are queued for the audio callback. Outside `Active`,
Tiny Keys sends the panic sequence directly through the prepared plugin when
possible.

## Persistence

Settings file:

`~/Library/Application Support/Tiny Keys/settings.xml`

Plugin state file:

`~/Library/Application Support/Tiny Keys/plugin-state.bin`

Saved settings include selected plugin path, MIDI input identifier, audio output
identifier, sample rate, buffer size, launch mode, and
`releaseAudioInSoftStandby`.

Plugin state is captured through `AudioProcessor::getStateInformation()` and
restored through `AudioProcessor::setStateInformation()` when the plugin
identifier matches the saved identifier. The state save happens after the audio
callback is stopped during shutdown, standby, plugin replacement, or unsafe
resource teardown.

For same-computer app updates, the support folder stays in place and the next
app build reuses it. For another computer, copy
`~/Library/Application Support/Tiny Keys/` to the same path on that computer.
The VST3 plugin and any plugin-owned content, such as sample libraries, must be
installed separately.

## Launch At Login

Launch at Login is controlled by the settings window. When enabled, Tiny Keys
writes:

`~/Library/LaunchAgents/com.tinykeys.TinyKeys.plist`

The LaunchAgent runs:

`/usr/bin/open -gj /path/to/Tiny Keys.app`

This starts the app at the next user login without requiring a signed
`SMAppService` registration. If the app bundle moves, toggling Launch at Login
off and on rewrites the plist with the new path.

Launch at Login should be enabled after the app is copied to its stable install
location, normally `/Applications/Tiny Keys.app`.

## Distribution

`scripts/package_release.sh` builds Release and writes:

- `dist/TinyKeys-macOS.dmg`
- `dist/TinyKeys-macOS-app.zip`

The DMG contains `Tiny Keys.app`, an `/Applications` symlink, and
`README-FIRST.txt`. The app is ad-hoc signed. First launch on another Mac may
require Control-click Open unless the app is Developer ID signed and notarized.

## Tests

`tests/TinyKeysTests.cpp` covers:

- settings round trip
- panic sequence size and ordering
- bounded MIDI queue overflow behavior
- fake transition ordering

Run:

```sh
/Users/Hum/Library/Python/3.12/bin/cmake --build build --config Debug
build/TinyKeysTests_artefacts/Debug/TinyKeysTests
```

## Known Limits

- VST3 instruments only.
- One plugin at a time.
- One MIDI input at a time.
- Stereo output only.
- No AU support.
- No global plugin scanning.
- No timeline, transport, recorder, mixer, or preset browser.
- Long MIDI messages and SysEx are not routed.
- Unsigned dev app. macOS security prompts are expected.
