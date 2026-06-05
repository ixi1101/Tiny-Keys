#include "EngineMode.h"

namespace tinykeys
{

juce::String toDisplayString (EngineMode mode)
{
    switch (mode)
    {
        case EngineMode::Active:       return "Active";
        case EngineMode::SoftStandby:  return "Soft Standby";
        case EngineMode::FullStandby:  return "Full Standby";
        case EngineMode::Disabled:     return "Disabled";
        case EngineMode::Error:        return "Error";
    }

    return "Unknown";
}

EngineMode engineModeFromString (const juce::String& text)
{
    const auto normalised = text.trim().toLowerCase();

    if (normalised == "soft standby" || normalised == "softstandby")
        return EngineMode::SoftStandby;

    if (normalised == "full standby" || normalised == "fullstandby")
        return EngineMode::FullStandby;

    if (normalised == "disabled")
        return EngineMode::Disabled;

    if (normalised == "error")
        return EngineMode::Error;

    return EngineMode::Active;
}

} // namespace tinykeys
