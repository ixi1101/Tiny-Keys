Tiny Keys
=========

Tiny Keys is a macOS menu-bar app that hosts one VST3 instrument.

It connects one MIDI controller to one VST3 plugin and sends the plugin audio to
one stereo output device. It is built for quick playing and quick standby when
another app needs the same MIDI or audio device.


Requirements
------------

- macOS latest target used by this build
- one VST3 instrument plugin
- optional MIDI controller
- stereo audio output device

Tiny Keys is an unsigned development app. macOS may ask for permission before it
opens or accesses devices.

Repository Map
--------------

See `docs/repository-layout.md` for the maintained source tree map.

Main folders:

- `src/` - app, engine, and storage code
- `tests/` - unit tests
- `docs/` - architecture and maintainer docs
- `resources/` - app icon assets
- `packaging/` - macOS bundle and distribution files
- `scripts/` - build and export automation


Install On Another Mac
----------------------

Build a distributable DMG and zip:

    scripts/package_release.sh

Outputs:

    dist/TinyKeys-macOS.dmg
    dist/TinyKeys-macOS-app.zip

On the other Mac:

1. Open TinyKeys-macOS.dmg.
2. Drag Tiny Keys.app to Applications.
3. Eject the DMG.
4. Double-click /Applications/Tiny Keys.app.

Tiny Keys has no Dock icon. Use the Tiny Keys menu-bar item.

Because this is an unsigned development build, macOS may block first launch. If
that happens, Control-click Tiny Keys.app, choose Open, then confirm Open. After
that, normal double-click launch should work on that Mac.


Build And Run
-------------

From `/Users/Hum/Documents/GitHub/TinyKeys`:

    /Users/Hum/Library/Python/3.12/bin/cmake -S . -B build -G Xcode
    /Users/Hum/Library/Python/3.12/bin/cmake --build build --config Debug
    open -n "build/TinyKeys_artefacts/Debug/Tiny Keys.app"

The app has no Dock icon. Use the Tiny Keys menu-bar item.


First Setup
-----------

1. Open Tiny Keys.
2. Click the Tiny Keys menu-bar item.
3. Choose Settings.
4. Pick a VST3 instrument.
5. Pick a MIDI input.
6. Pick an audio output.
7. Pick sample rate and buffer size.
8. If Tiny Keys is already in Applications, turn on Launch Tiny Keys at Login if
   you want Tiny Keys to open when you log in.
9. Choose Set Active from the menu.
10. Play the MIDI controller.

Use Show Plugin Editor to open the plugin's own editor window.


Menu Commands
-------------

Set Active

Opens audio, prepares the plugin, opens MIDI, and routes MIDI into the plugin.

Set Soft Standby

Sends panic, clears queued MIDI, and releases the MIDI input. The plugin stays
loaded. Audio stays open unless Release audio in Soft Standby is enabled.

Set Full Standby

Sends panic, clears queued MIDI, releases MIDI, and releases audio. Plugin
selection and saved state remain.

Show Plugin Editor

Opens the selected plugin editor. If the plugin has no custom editor, Tiny Keys
shows a generic editor.

Panic

Sends sustain off, all notes off, all sound off, and note off for every note on
every MIDI channel.

Settings

Opens device and plugin settings.

Launch Tiny Keys at Login

Opens Tiny Keys automatically at user login.

Tiny Keys implements this with a per-user LaunchAgent:

    ~/Library/LaunchAgents/com.tinykeys.TinyKeys.plist

Enable this after Tiny Keys.app has been copied to its final location, normally:

    /Applications/Tiny Keys.app

If you enable it while running from a build folder or a mounted DMG, the
LaunchAgent will point at that temporary path. To fix that, open the installed
copy from Applications, turn Launch Tiny Keys at Login off, then turn it on
again.

Quit

Saves state where possible and exits.


Standby Use
-----------

Use Soft Standby when another app needs the MIDI controller but you want Tiny
Keys to resume fast.

Use Full Standby when another app needs the MIDI controller and the audio output
device.

Enable Release audio in Soft Standby if Soft Standby should also release the
audio output.


Saved Files
-----------

Tiny Keys stores app settings here:

    ~/Library/Application Support/Tiny Keys/settings.xml

Tiny Keys stores plugin state here:

    ~/Library/Application Support/Tiny Keys/plugin-state.bin

Tiny Keys stores Launch at Login here:

    ~/Library/LaunchAgents/com.tinykeys.TinyKeys.plist

Delete those files only when you want to reset Tiny Keys.

To move the same Tiny Keys setup to another Mac, copy this folder to the same
path on the other Mac:

    ~/Library/Application Support/Tiny Keys/

You can create a zip of the current user's Tiny Keys settings with:

    scripts/export_user_settings.sh

The VST3 plugin and any sample libraries it needs must also be installed on the
other Mac. If a MIDI input, audio output, or plugin path is different on the
other Mac, Tiny Keys stays open and lets you choose a replacement in Settings.


Troubleshooting
---------------

No Dock icon

Expected. Tiny Keys is a menu-bar app.

No sound

Check that the app is Active, the plugin is selected, the audio output is
available, and the plugin output is not muted.

MIDI controller does not work

Check Settings. If the selected MIDI input is missing, choose it again or choose
another available input.

Another app cannot use the MIDI controller

Choose Soft Standby or Full Standby. Tiny Keys releases the MIDI input in both
standby modes.

Another app cannot use the audio output

Choose Full Standby, or enable Release audio in Soft Standby and then choose
Soft Standby.

Plugin is missing or fails to load

Tiny Keys stays open and reports the status. Choose another VST3 instrument from
Settings.

Plugin settings did not come across to another Mac

Copy ~/Library/Application Support/Tiny Keys/ from the old Mac to the same path
on the new Mac. Also install the same VST3 plugin and any sample libraries used
inside the plugin.

Launch at Login opens an old app copy

Open the current Tiny Keys app, go to Settings, turn Launch Tiny Keys at Login
off, then turn it on again.

Long SysEx messages do not reach the plugin

Expected. Tiny Keys routes short MIDI messages only.


Test Command
------------

Run the unit-test target:

    build/TinyKeysTests_artefacts/Debug/TinyKeysTests


Current Limits
--------------

- one VST3 instrument
- one MIDI input
- one stereo audio output
- no AU support
- no global plugin scan
- no recorder
- no timeline
- no mixer
