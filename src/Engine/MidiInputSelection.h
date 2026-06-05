#pragma once

#include <juce_audio_devices/juce_audio_devices.h>

namespace tinykeys
{

struct MidiInputSelectionResult
{
    juce::MidiDeviceInfo device;
    bool found = false;
    bool repairedByName = false;
    bool ambiguousName = false;
};

/** Resolves a persisted MIDI input against currently available devices. */
MidiInputSelectionResult resolveMidiInputSelection (const juce::String& selectedIdentifier,
                                                    const juce::String& selectedName,
                                                    const juce::Array<juce::MidiDeviceInfo>& availableDevices);

} // namespace tinykeys
