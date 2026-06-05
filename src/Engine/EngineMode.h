#pragma once

#include <juce_core/juce_core.h>

namespace tinykeys
{

/** Runtime ownership state for Tiny Keys audio, MIDI, and plugin resources. */
enum class EngineMode
{
    Active,
    SoftStandby,
    FullStandby,
    Disabled,
    Error
};

/** Returns the menu/settings label for an engine mode. */
juce::String toDisplayString (EngineMode mode);

/** Parses a persisted engine mode name, falling back to Active. */
EngineMode engineModeFromString (const juce::String& text);

} // namespace tinykeys
