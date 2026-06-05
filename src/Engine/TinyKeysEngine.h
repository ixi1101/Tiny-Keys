#pragma once

#include <atomic>
#include <memory>

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>

#include "EngineMode.h"
#include "MidiEventQueue.h"
#include "Storage/AppSettings.h"

namespace tinykeys
{

class TinyKeysEngine final : public juce::AudioIODeviceCallback,
                             private juce::MidiInputCallback
{
public:
    struct Snapshot
    {
        EngineMode mode = EngineMode::Disabled;
        juce::String pluginName;
        juce::String midiInputName;
        juce::String audioOutputName;
        double sampleRate = 0.0;
        int bufferSize = 0;
        juce::String status;
        bool pluginLoaded = false;
        bool midiInputOpen = false;
        bool audioOutputOpen = false;
        uint64_t droppedMidiMessages = 0;
    };

    class Listener
    {
    public:
        virtual ~Listener() = default;
        virtual void engineChanged() {}
        virtual void pluginAboutToUnload() {}
    };

    /** Creates the engine with the default settings store. */
    TinyKeysEngine();

    /** Creates the engine with an explicit settings store. */
    explicit TinyKeysEngine (AppSettingsStore settingsStore);

    ~TinyKeysEngine() override;

    /** Loads saved plugin/settings and enters the configured launch mode. */
    void start();

    /** Sends panic if possible, saves plugin state, and releases resources. */
    void shutdown();

    /** Changes engine mode and applies resource ownership rules. */
    void setMode (EngineMode targetMode);

    /** Queues or directly applies the robust all-channel panic sequence. */
    void panic();

    /** Loads one VST3 bundle/file path and persists it as the selected plugin. */
    void setPluginPath (const juce::File& path);

    /** Selects a MIDI input and reopens it immediately when active. */
    void setMidiInput (const juce::MidiDeviceInfo& device);

    /** Clears the selected MIDI input and closes the currently-open device. */
    void clearMidiInput();

    /** Selects an audio output and restarts audio when required. */
    void setAudioOutputDeviceName (const juce::String& deviceName);

    /** Selects sample rate and restarts audio when required. */
    void setSampleRate (double sampleRate);

    /** Selects buffer size and restarts audio when required. */
    void setBufferSize (int bufferSize);

    /** Sets default launch mode for future app launches. */
    void setLaunchMode (EngineMode launchMode);

    /** Sets whether Soft Standby releases the audio output. */
    void setReleaseAudioInSoftStandby (bool shouldRelease);

    /** Creates the selected plugin editor, or a generic editor if needed. */
    std::unique_ptr<juce::AudioProcessorEditor> createPluginEditor();

    /** Saves current plugin state to Application Support. */
    void savePluginState();

    /** Returns a UI-safe snapshot of current state. */
    Snapshot getSnapshot() const;

    /** Returns current persisted settings. */
    AppSettings getSettings() const;

    /** Returns available MIDI inputs. */
    juce::Array<juce::MidiDeviceInfo> getAvailableMidiInputs() const;

    /** Returns available audio output device names. */
    juce::StringArray getAvailableAudioOutputDeviceNames();

    /** Returns supported sample rates for current device, or common defaults. */
    juce::Array<double> getAvailableSampleRates() const;

    /** Returns supported buffer sizes for current device, or common defaults. */
    juce::Array<int> getAvailableBufferSizes() const;

    void addListener (Listener& listener);
    void removeListener (Listener& listener);

    void audioDeviceIOCallbackWithContext (const float* const* inputChannelData,
                                           int numInputChannels,
                                           float* const* outputChannelData,
                                           int numOutputChannels,
                                           int numSamples,
                                           const juce::AudioIODeviceCallbackContext& context) override;
    void audioDeviceAboutToStart (juce::AudioIODevice* device) override;
    void audioDeviceStopped() override;

private:
    static constexpr size_t midiQueueCapacity = 4096;
    static constexpr int maxRenderBlockSize = 8192;

    void handleIncomingMidiMessage (juce::MidiInput* source, const juce::MidiMessage& message) override;
    void handlePartialSysexMessage (juce::MidiInput*, const juce::uint8*, int, double) override {}

    void loadSelectedPlugin();
    void unloadPlugin();
    bool scanVST3Plugin (const juce::File& path, juce::PluginDescription& description);
    juce::AudioPluginFormat* getVST3Format() const;
    bool openAudioOutput();
    void releaseAudioOutput();
    bool preparePluginForAudioDevice();
    void releasePluginResources();
    void attachAudioCallback();
    void stopAudioCallback();
    bool openMidiInput();
    bool openMidiInput (const juce::Array<juce::MidiDeviceInfo>& availableDevices);
    void closeMidiInput();
    void handleMidiDeviceListChanged();
    void sendPanicToPluginNow();
    void enqueuePanic();
    void restartForCurrentMode();
    void updateActualAudioSettings();
    void persistSettings();
    void setStatus (juce::String newStatus);
    void notifyChanged();
    void notifyPluginAboutToUnload();

    AppSettingsStore store;
    AppSettings settings;
    juce::AudioDeviceManager audioDeviceManager;
    juce::AudioPluginFormatManager pluginFormatManager;
    juce::KnownPluginList pluginList;
    std::unique_ptr<juce::AudioPluginInstance> plugin;
    juce::PluginDescription pluginDescription;
    std::unique_ptr<juce::MidiInput> midiInput;
    juce::Array<juce::MidiDeviceInfo> lastKnownMidiInputs;
    juce::MidiDeviceListConnection midiDeviceListConnection;
    MidiEventQueue<midiQueueCapacity> midiQueue;
    juce::AudioBuffer<float> renderBuffer;
    juce::MidiBuffer audioMidiBuffer;
    std::atomic<juce::AudioPluginInstance*> realtimePlugin { nullptr };
    juce::ListenerList<Listener> listeners;
    EngineMode mode = EngineMode::Disabled;
    juce::String status = "Choose a VST3 plugin.";
    bool audioCallbackAttached = false;
    bool pluginPrepared = false;
    double preparedSampleRate = 0.0;
    int preparedBufferSize = 0;
    double actualSampleRate = 0.0;
    int actualBufferSize = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TinyKeysEngine)
};

} // namespace tinykeys
