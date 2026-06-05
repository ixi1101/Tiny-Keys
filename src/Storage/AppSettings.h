#pragma once

#include <juce_core/juce_core.h>

#include "Engine/EngineMode.h"

namespace tinykeys
{

struct AppSettings
{
    juce::File pluginPath;
    juce::String pluginIdentifier;
    juce::String pluginName;
    juce::String midiInputIdentifier;
    juce::String midiInputName;
    juce::String audioOutputDeviceName;
    double sampleRate = 48000.0;
    int bufferSize = 128;
    EngineMode launchMode = EngineMode::Active;
    bool releaseAudioInSoftStandby = false;
};

class AppSettingsStore
{
public:
    /** Creates a store rooted at ~/Library/Application Support/Tiny Keys. */
    AppSettingsStore();

    /** Creates a store rooted at the supplied directory. */
    explicit AppSettingsStore (juce::File rootDirectory);

    /** Loads settings from disk, using defaults for missing values. */
    AppSettings load() const;

    /** Writes settings to disk as XML. */
    void save (const AppSettings& settings) const;

    /** Returns plugin state file path for the current store root. */
    juce::File getPluginStateFile() const;

    /** Returns the backing root directory. */
    const juce::File& getRootDirectory() const noexcept { return root; }

    /** Returns the default Application Support root. */
    static juce::File defaultRootDirectory();

private:
    juce::File root;
};

} // namespace tinykeys
