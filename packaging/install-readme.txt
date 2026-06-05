Tiny Keys Install
=================

1. Drag Tiny Keys.app to Applications.
2. Eject this disk image.
3. Double-click /Applications/Tiny Keys.app.
4. Use the Tiny Keys item in the macOS menu bar.

Tiny Keys has no Dock icon. That is expected.

If macOS blocks first launch because this is an unsigned development build,
Control-click Tiny Keys.app, choose Open, then confirm Open. After that, normal
double-click launch should work on that Mac.

First Setup
-----------

1. Click the Tiny Keys menu-bar item.
2. Choose Settings.
3. Pick a VST3 instrument.
4. Pick MIDI input and audio output.
5. Choose Set Active.

Launch At Login
---------------

In Settings, enable Launch Tiny Keys at Login after the app has been copied to
Applications. Do not enable Launch at Login while running Tiny Keys from this
disk image, because the disk image path is temporary.

Saved Settings
--------------

Tiny Keys saves app settings and plugin state here:

~/Library/Application Support/Tiny Keys/

To move the same Tiny Keys setup to another Mac, copy that folder to the same
location on the other Mac. The VST3 plugin and its sample libraries must also be
installed on the other Mac.
