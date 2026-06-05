#pragma once

#include <juce_core/juce_core.h>

namespace tinykeys::LaunchAtLogin
{

struct Status
{
    bool enabled = false;
    bool enabledForThisApp = false;
    juce::String detail;
};

/** Returns the per-user LaunchAgent status for the current app bundle. */
Status getStatus();

/** Enables or disables per-user launch at login for the current app bundle. */
bool setEnabled (bool shouldEnable, juce::String& errorMessage);

/** Returns ~/Library/LaunchAgents/com.tinykeys.TinyKeys.plist. */
juce::File getLaunchAgentFile();

} // namespace tinykeys::LaunchAtLogin
