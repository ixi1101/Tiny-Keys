#include "TinyKeysEngine.h"

#include "MidiInputSelection.h"
#include "Panic.h"

#include <array>

namespace tinykeys
{

namespace
{
constexpr auto* noPluginStatus = "Choose a VST3 plugin.";

juce::Array<double> commonSampleRates()
{
    return { 44100.0, 48000.0, 88200.0, 96000.0, 192000.0 };
}

juce::Array<int> commonBufferSizes()
{
    return { 64, 128, 256, 512, 1024 };
}

template <typename Value>
Value chooseClosest (const juce::Array<Value>& values, Value requested, Value fallback)
{
    if (values.isEmpty())
        return fallback;

    auto closest = values.getFirst();
    auto closestDistance = std::abs ((double) closest - (double) requested);

    for (auto value : values)
    {
        const auto distance = std::abs ((double) value - (double) requested);

        if (distance < closestDistance)
        {
            closest = value;
            closestDistance = distance;
        }
    }

    return closest;
}

void clearOutputs (float* const* outputChannelData, int numOutputChannels, int numSamples) noexcept
{
    for (int channel = 0; channel < numOutputChannels; ++channel)
        if (outputChannelData[channel] != nullptr)
            juce::FloatVectorOperations::clear (outputChannelData[channel], numSamples);
}
} // namespace

TinyKeysEngine::TinyKeysEngine()
    : TinyKeysEngine (AppSettingsStore())
{
}

TinyKeysEngine::TinyKeysEngine (AppSettingsStore settingsStore)
    : store (std::move (settingsStore))
{
    juce::addDefaultFormatsToManager (pluginFormatManager);
    renderBuffer.setSize (2, maxRenderBlockSize, false, false, true);
    audioMidiBuffer.ensureSize (midiQueueCapacity * 12);
    lastKnownMidiInputs = juce::MidiInput::getAvailableDevices();
    midiDeviceListConnection = juce::MidiDeviceListConnection::make ([this]
    {
        handleMidiDeviceListChanged();
    });
}

TinyKeysEngine::~TinyKeysEngine()
{
    shutdown();
}

void TinyKeysEngine::start()
{
    settings = store.load();
    loadSelectedPlugin();

    if (plugin == nullptr)
    {
        mode = settings.pluginPath == juce::File() ? EngineMode::Disabled : EngineMode::Error;
        notifyChanged();
        return;
    }

    setMode (settings.launchMode);
}

void TinyKeysEngine::shutdown()
{
    stopAudioCallback();
    sendPanicToPluginNow();
    midiQueue.flush();
    closeMidiInput();
    savePluginState();
    releasePluginResources();
    releaseAudioOutput();
}

void TinyKeysEngine::setMode (EngineMode targetMode)
{
    if (targetMode == EngineMode::Error)
    {
        stopAudioCallback();
        sendPanicToPluginNow();
        midiQueue.flush();
        closeMidiInput();
        savePluginState();
        releaseAudioOutput();
        mode = EngineMode::Error;
        notifyChanged();
        return;
    }

    if (targetMode == EngineMode::Disabled)
    {
        stopAudioCallback();
        sendPanicToPluginNow();
        midiQueue.flush();
        closeMidiInput();
        savePluginState();
        releaseAudioOutput();
        mode = EngineMode::Disabled;
        setStatus (plugin == nullptr ? noPluginStatus : "Disabled.");
        return;
    }

    if (plugin == nullptr)
    {
        mode = EngineMode::Disabled;
        setStatus (noPluginStatus);
        return;
    }

    if (targetMode == EngineMode::Active)
    {
        stopAudioCallback();

        if (! openAudioOutput())
        {
            mode = EngineMode::Error;
            notifyChanged();
            return;
        }

        if (! preparePluginForAudioDevice())
        {
            mode = EngineMode::Error;
            notifyChanged();
            return;
        }

        attachAudioCallback();
        const auto midiOpened = openMidiInput();
        mode = EngineMode::Active;

        if (midiOpened)
            setStatus ("Active.");
        else
            notifyChanged();

        return;
    }

    stopAudioCallback();
    sendPanicToPluginNow();
    midiQueue.flush();
    closeMidiInput();
    savePluginState();

    if (targetMode == EngineMode::SoftStandby)
    {
        if (settings.releaseAudioInSoftStandby)
        {
            releasePluginResources();
            releaseAudioOutput();
        }
        else
        {
            openAudioOutput();
        }

        mode = EngineMode::SoftStandby;
        setStatus (settings.releaseAudioInSoftStandby
                       ? "Soft Standby. MIDI and audio released."
                       : "Soft Standby. MIDI released; audio device kept open.");
        return;
    }

    releasePluginResources();
    releaseAudioOutput();
    mode = EngineMode::FullStandby;
    setStatus ("Full Standby. MIDI and audio released.");
}

void TinyKeysEngine::panic()
{
    if (mode == EngineMode::Active)
    {
        enqueuePanic();
        setStatus ("Panic queued.");
        return;
    }

    sendPanicToPluginNow();
    setStatus ("Panic sent.");
}

void TinyKeysEngine::setPluginPath (const juce::File& path)
{
    stopAudioCallback();
    sendPanicToPluginNow();
    midiQueue.flush();
    savePluginState();
    unloadPlugin();

    settings.pluginPath = path;
    settings.pluginIdentifier.clear();
    settings.pluginName.clear();
    persistSettings();

    loadSelectedPlugin();
    restartForCurrentMode();
}

void TinyKeysEngine::setMidiInput (const juce::MidiDeviceInfo& device)
{
    settings.midiInputIdentifier = device.identifier;
    settings.midiInputName = device.name;
    persistSettings();

    if (mode == EngineMode::Active)
    {
        closeMidiInput();
        openMidiInput();
    }

    notifyChanged();
}

void TinyKeysEngine::clearMidiInput()
{
    settings.midiInputIdentifier.clear();
    settings.midiInputName.clear();
    persistSettings();
    closeMidiInput();
    notifyChanged();
}

void TinyKeysEngine::setAudioOutputDeviceName (const juce::String& deviceName)
{
    settings.audioOutputDeviceName = deviceName;
    persistSettings();
    restartForCurrentMode();
}

void TinyKeysEngine::setSampleRate (double sampleRate)
{
    settings.sampleRate = sampleRate;
    persistSettings();
    restartForCurrentMode();
}

void TinyKeysEngine::setBufferSize (int bufferSize)
{
    settings.bufferSize = bufferSize;
    persistSettings();
    restartForCurrentMode();
}

void TinyKeysEngine::setLaunchMode (EngineMode launchMode)
{
    settings.launchMode = launchMode;
    persistSettings();
    notifyChanged();
}

void TinyKeysEngine::setReleaseAudioInSoftStandby (bool shouldRelease)
{
    settings.releaseAudioInSoftStandby = shouldRelease;
    persistSettings();

    if (mode == EngineMode::SoftStandby)
        setMode (EngineMode::SoftStandby);
    else
        notifyChanged();
}

std::unique_ptr<juce::AudioProcessorEditor> TinyKeysEngine::createPluginEditor()
{
    if (plugin == nullptr)
        return {};

    if (plugin->hasEditor())
        return juce::rawToUniquePtr (plugin->createEditorAndMakeActive());

    return std::make_unique<juce::GenericAudioProcessorEditor> (*plugin);
}

void TinyKeysEngine::savePluginState()
{
    if (plugin == nullptr)
        return;

    juce::MemoryBlock state;
    plugin->getStateInformation (state);

    store.getRootDirectory().createDirectory();
    store.getPluginStateFile().replaceWithData (state.getData(), state.getSize());
}

TinyKeysEngine::Snapshot TinyKeysEngine::getSnapshot() const
{
    Snapshot snapshot;
    snapshot.mode = mode;
    snapshot.pluginName = settings.pluginName.isNotEmpty() ? settings.pluginName : "None";
    snapshot.midiInputName = midiInput != nullptr ? midiInput->getName()
                                                  : (settings.midiInputName.isNotEmpty() ? settings.midiInputName : "None");
    snapshot.audioOutputName = audioDeviceManager.getCurrentAudioDevice() != nullptr
                                   ? audioDeviceManager.getCurrentAudioDevice()->getName()
                                   : (settings.audioOutputDeviceName.isNotEmpty() ? settings.audioOutputDeviceName : "None");
    snapshot.sampleRate = actualSampleRate > 0.0 ? actualSampleRate : settings.sampleRate;
    snapshot.bufferSize = actualBufferSize > 0 ? actualBufferSize : settings.bufferSize;
    snapshot.status = status;
    snapshot.pluginLoaded = plugin != nullptr;
    snapshot.midiInputOpen = midiInput != nullptr;
    snapshot.audioOutputOpen = audioDeviceManager.getCurrentAudioDevice() != nullptr;
    snapshot.droppedMidiMessages = midiQueue.getDroppedCount();
    return snapshot;
}

AppSettings TinyKeysEngine::getSettings() const
{
    return settings;
}

juce::Array<juce::MidiDeviceInfo> TinyKeysEngine::getAvailableMidiInputs() const
{
    return juce::MidiInput::getAvailableDevices();
}

juce::StringArray TinyKeysEngine::getAvailableAudioOutputDeviceNames()
{
    juce::StringArray names;
    juce::OwnedArray<juce::AudioIODeviceType> types;
    audioDeviceManager.createAudioDeviceTypes (types);

    for (auto* type : types)
    {
        type->scanForDevices();
        names.addArray (type->getDeviceNames (false));
    }

    names.removeDuplicates (false);
    return names;
}

juce::Array<double> TinyKeysEngine::getAvailableSampleRates() const
{
    if (auto* device = audioDeviceManager.getCurrentAudioDevice())
        return device->getAvailableSampleRates();

    return commonSampleRates();
}

juce::Array<int> TinyKeysEngine::getAvailableBufferSizes() const
{
    if (auto* device = audioDeviceManager.getCurrentAudioDevice())
        return device->getAvailableBufferSizes();

    return commonBufferSizes();
}

void TinyKeysEngine::addListener (Listener& listener)
{
    listeners.add (&listener);
}

void TinyKeysEngine::removeListener (Listener& listener)
{
    listeners.remove (&listener);
}

void TinyKeysEngine::audioDeviceIOCallbackWithContext (const float* const*,
                                                       int,
                                                       float* const* outputChannelData,
                                                       int numOutputChannels,
                                                       int numSamples,
                                                       const juce::AudioIODeviceCallbackContext&)
{
    clearOutputs (outputChannelData, numOutputChannels, numSamples);

    auto* processor = realtimePlugin.load (std::memory_order_acquire);

    if (processor == nullptr || numOutputChannels <= 0 || numSamples <= 0 || numSamples > renderBuffer.getNumSamples())
        return;

    renderBuffer.clear (0, numSamples);
    audioMidiBuffer.clear();

    MidiPacket packet;

    while (midiQueue.pop (packet))
        audioMidiBuffer.addEvent (packet.bytes.data(), packet.size, 0);

    std::array<float*, 2> processChannels {
        renderBuffer.getWritePointer (0),
        renderBuffer.getWritePointer (1)
    };
    juce::AudioBuffer<float> processBuffer (processChannels.data(), (int) processChannels.size(), numSamples);

    processor->processBlock (processBuffer, audioMidiBuffer);

    const auto channelsToCopy = juce::jmin (numOutputChannels, renderBuffer.getNumChannels());

    for (int channel = 0; channel < channelsToCopy; ++channel)
        if (outputChannelData[channel] != nullptr)
            juce::FloatVectorOperations::copy (outputChannelData[channel],
                                               renderBuffer.getReadPointer (channel),
                                               numSamples);
}

void TinyKeysEngine::audioDeviceAboutToStart (juce::AudioIODevice* device)
{
    if (device == nullptr)
        return;

    actualSampleRate = device->getCurrentSampleRate();
    actualBufferSize = device->getCurrentBufferSizeSamples();
    settings.audioOutputDeviceName = device->getName();
    settings.sampleRate = chooseClosest (device->getAvailableSampleRates(), actualSampleRate, actualSampleRate);
    settings.bufferSize = chooseClosest (device->getAvailableBufferSizes(), actualBufferSize, actualBufferSize);
    persistSettings();

    if (actualBufferSize > 0 && actualBufferSize <= maxRenderBlockSize)
        renderBuffer.setSize (2, actualBufferSize, false, false, true);
}

void TinyKeysEngine::audioDeviceStopped()
{
    realtimePlugin.store (nullptr, std::memory_order_release);
}

void TinyKeysEngine::handleIncomingMidiMessage (juce::MidiInput*, const juce::MidiMessage& message)
{
    MidiPacket packet;

    if (MidiPacket::fromMessage (message, packet))
        midiQueue.push (packet);
}

void TinyKeysEngine::loadSelectedPlugin()
{
    if (settings.pluginPath == juce::File())
    {
        setStatus (noPluginStatus);
        return;
    }

    if (! settings.pluginPath.exists())
    {
        mode = EngineMode::Error;
        setStatus ("Selected plugin is missing.");
        return;
    }

    juce::PluginDescription description;

    if (! scanVST3Plugin (settings.pluginPath, description))
    {
        mode = EngineMode::Error;
        setStatus ("No VST3 instrument found at selected path.");
        return;
    }

    juce::String error;
    auto instance = pluginFormatManager.createPluginInstance (description,
                                                              settings.sampleRate,
                                                              settings.bufferSize,
                                                              error);

    if (instance == nullptr)
    {
        mode = EngineMode::Error;
        setStatus ("Plugin load failed: " + error);
        return;
    }

    const auto newIdentifier = description.createIdentifierString();

    if (settings.pluginIdentifier == newIdentifier && store.getPluginStateFile().existsAsFile())
    {
        juce::MemoryBlock state;

        if (store.getPluginStateFile().loadFileAsData (state))
            instance->setStateInformation (state.getData(), (int) state.getSize());
    }

    pluginDescription = description;
    plugin = std::move (instance);
    settings.pluginIdentifier = newIdentifier;
    settings.pluginName = description.name;
    persistSettings();
    setStatus ("Plugin loaded.");
}

void TinyKeysEngine::unloadPlugin()
{
    if (plugin == nullptr)
        return;

    notifyPluginAboutToUnload();
    releasePluginResources();
    realtimePlugin.store (nullptr, std::memory_order_release);
    plugin.reset();
    pluginDescription = {};
}

bool TinyKeysEngine::scanVST3Plugin (const juce::File& path, juce::PluginDescription& description)
{
    auto* format = getVST3Format();

    if (format == nullptr)
        return false;

    juce::OwnedArray<juce::PluginDescription> found;

    if (! pluginList.scanAndAddFile (path.getFullPathName(), false, found, *format))
        return false;

    if (found.isEmpty())
        return false;

    for (auto* candidate : found)
    {
        if (candidate != nullptr && candidate->isInstrument)
        {
            description = *candidate;
            return true;
        }
    }

    description = *found.getFirst();
    return true;
}

juce::AudioPluginFormat* TinyKeysEngine::getVST3Format() const
{
    for (int i = 0; i < pluginFormatManager.getNumFormats(); ++i)
    {
        auto* format = pluginFormatManager.getFormat (i);

        if (format != nullptr && format->getName().equalsIgnoreCase ("VST3"))
            return format;
    }

    return nullptr;
}

bool TinyKeysEngine::openAudioOutput()
{
    if (audioDeviceManager.getCurrentAudioDevice() != nullptr)
    {
        updateActualAudioSettings();
        return true;
    }

    juce::AudioDeviceManager::AudioDeviceSetup setup;
    setup.inputDeviceName.clear();
    setup.outputDeviceName = settings.audioOutputDeviceName;
    setup.sampleRate = settings.sampleRate;
    setup.bufferSize = settings.bufferSize;
    setup.useDefaultInputChannels = false;
    setup.inputChannels.clear();
    setup.useDefaultOutputChannels = true;

    auto error = audioDeviceManager.initialise (0, 2, nullptr, true, {}, &setup);

    if (error.isNotEmpty())
    {
        setup.outputDeviceName.clear();
        error = audioDeviceManager.initialise (0, 2, nullptr, true, {}, &setup);
    }

    if (error.isNotEmpty())
    {
        setup.sampleRate = 0.0;
        setup.bufferSize = 0;
        error = audioDeviceManager.initialise (0, 2, nullptr, true, {}, &setup);
    }

    if (error.isNotEmpty())
    {
        setStatus ("Audio output failed: " + error);
        return false;
    }

    updateActualAudioSettings();
    persistSettings();
    return true;
}

void TinyKeysEngine::releaseAudioOutput()
{
    stopAudioCallback();
    audioDeviceManager.closeAudioDevice();
    actualSampleRate = 0.0;
    actualBufferSize = 0;
}

bool TinyKeysEngine::preparePluginForAudioDevice()
{
    if (plugin == nullptr)
        return false;

    auto sampleRate = settings.sampleRate;
    auto bufferSize = settings.bufferSize;

    if (auto* device = audioDeviceManager.getCurrentAudioDevice())
    {
        sampleRate = device->getCurrentSampleRate();
        bufferSize = device->getCurrentBufferSizeSamples();
    }

    if (pluginPrepared
        && juce::approximatelyEqual (preparedSampleRate, sampleRate)
        && preparedBufferSize == bufferSize)
    {
        realtimePlugin.store (plugin.get(), std::memory_order_release);
        return true;
    }

    releasePluginResources();

    auto layout = plugin->getBusesLayout();

    for (int i = 0; i < layout.inputBuses.size(); ++i)
        layout.inputBuses.set (i, juce::AudioChannelSet::disabled());

    if (layout.outputBuses.size() > 0)
    {
        layout.outputBuses.set (0, juce::AudioChannelSet::stereo());

        for (int i = 1; i < layout.outputBuses.size(); ++i)
            layout.outputBuses.set (i, juce::AudioChannelSet::disabled());

        if (! plugin->setBusesLayout (layout))
        {
            layout.outputBuses.set (0, juce::AudioChannelSet::mono());
            plugin->setBusesLayout (layout);
        }
    }

    plugin->setRateAndBufferSizeDetails (sampleRate, bufferSize);
    plugin->prepareToPlay (sampleRate, bufferSize);
    pluginPrepared = true;
    preparedSampleRate = sampleRate;
    preparedBufferSize = bufferSize;
    realtimePlugin.store (plugin.get(), std::memory_order_release);
    return true;
}

void TinyKeysEngine::releasePluginResources()
{
    realtimePlugin.store (nullptr, std::memory_order_release);

    if (plugin != nullptr && pluginPrepared)
        plugin->releaseResources();

    pluginPrepared = false;
    preparedSampleRate = 0.0;
    preparedBufferSize = 0;
}

void TinyKeysEngine::attachAudioCallback()
{
    if (! audioCallbackAttached)
    {
        audioDeviceManager.addAudioCallback (this);
        audioCallbackAttached = true;
    }
}

void TinyKeysEngine::stopAudioCallback()
{
    realtimePlugin.store (nullptr, std::memory_order_release);

    if (audioCallbackAttached)
    {
        audioDeviceManager.removeAudioCallback (this);
        audioCallbackAttached = false;
    }
}

bool TinyKeysEngine::openMidiInput()
{
    lastKnownMidiInputs = juce::MidiInput::getAvailableDevices();
    return openMidiInput (lastKnownMidiInputs);
}

bool TinyKeysEngine::openMidiInput (const juce::Array<juce::MidiDeviceInfo>& availableDevices)
{
    closeMidiInput();

    if (settings.midiInputIdentifier.isEmpty() && ! availableDevices.isEmpty())
    {
        const auto device = availableDevices.getFirst();
        settings.midiInputIdentifier = device.identifier;
        settings.midiInputName = device.name;
        persistSettings();
    }

    if (settings.midiInputIdentifier.isEmpty())
    {
        setStatus ("Active without MIDI input. No MIDI devices found.");
        return false;
    }

    const auto selection = resolveMidiInputSelection (settings.midiInputIdentifier,
                                                      settings.midiInputName,
                                                      availableDevices);

    if (! selection.found)
    {
        setStatus (selection.ambiguousName
                       ? "Selected MIDI input name matches multiple devices. Choose it again."
                       : "Selected MIDI input is missing.");
        return false;
    }

    if (settings.midiInputIdentifier != selection.device.identifier
        || settings.midiInputName != selection.device.name)
    {
        settings.midiInputIdentifier = selection.device.identifier;
        settings.midiInputName = selection.device.name;
        persistSettings();
    }

    midiInput = juce::MidiInput::openDevice (selection.device.identifier, this);

    if (midiInput == nullptr)
    {
        setStatus ("Could not open selected MIDI input.");
        return false;
    }

    midiInput->start();
    settings.midiInputIdentifier = midiInput->getIdentifier();
    settings.midiInputName = midiInput->getName();
    persistSettings();
    return true;
}

void TinyKeysEngine::closeMidiInput()
{
    if (midiInput != nullptr)
    {
        midiInput->stop();
        midiInput.reset();
    }
}

void TinyKeysEngine::handleMidiDeviceListChanged()
{
    const auto previousMidiInputs = lastKnownMidiInputs;
    lastKnownMidiInputs = juce::MidiInput::getAvailableDevices();

    if (mode != EngineMode::Active)
    {
        notifyChanged();
        return;
    }

    if (settings.midiInputIdentifier.isEmpty())
    {
        if (midiInput == nullptr)
        {
            if (openMidiInput (lastKnownMidiInputs))
                setStatus ("Active.");
            else
                notifyChanged();

            return;
        }

        notifyChanged();
        return;
    }

    const auto previousSelection = resolveMidiInputSelection (settings.midiInputIdentifier,
                                                              settings.midiInputName,
                                                              previousMidiInputs);
    const auto currentSelection = resolveMidiInputSelection (settings.midiInputIdentifier,
                                                             settings.midiInputName,
                                                             lastKnownMidiInputs);

    if (! currentSelection.found)
    {
        if (midiInput != nullptr)
        {
            enqueuePanic();
            closeMidiInput();
        }

        setStatus (currentSelection.ambiguousName
                       ? "Selected MIDI input name matches multiple devices. Choose it again."
                       : "Selected MIDI input is missing.");
        return;
    }

    const auto openIdentifier = midiInput != nullptr ? midiInput->getIdentifier() : juce::String();
    const auto shouldReopen = midiInput == nullptr
                              || openIdentifier != currentSelection.device.identifier
                              || ! previousSelection.found
                              || currentSelection.repairedByName;

    if (! shouldReopen)
    {
        notifyChanged();
        return;
    }

    enqueuePanic();

    if (openMidiInput (lastKnownMidiInputs))
        setStatus ("Active.");
    else
        notifyChanged();
}

void TinyKeysEngine::sendPanicToPluginNow()
{
    if (plugin == nullptr || ! pluginPrepared)
        return;

    juce::AudioBuffer<float> buffer;
    buffer.setSize (2, juce::jmax (1, actualBufferSize > 0 ? actualBufferSize : settings.bufferSize));
    buffer.clear();

    juce::MidiBuffer panicBuffer;
    panicBuffer.ensureSize (panicMidiMessageCount * 12);

    forEachPanicPacket ([&] (const MidiPacket& packet)
    {
        panicBuffer.addEvent (packet.bytes.data(), packet.size, 0);
    });

    plugin->processBlock (buffer, panicBuffer);
}

void TinyKeysEngine::enqueuePanic()
{
    midiQueue.flush();

    forEachPanicPacket ([&] (const MidiPacket& packet)
    {
        midiQueue.push (packet);
    });
}

void TinyKeysEngine::restartForCurrentMode()
{
    const auto target = mode;

    stopAudioCallback();
    releasePluginResources();
    releaseAudioOutput();

    if (target == EngineMode::Active || target == EngineMode::SoftStandby || target == EngineMode::FullStandby)
        setMode (target);
    else
        notifyChanged();
}

void TinyKeysEngine::updateActualAudioSettings()
{
    auto* device = audioDeviceManager.getCurrentAudioDevice();

    if (device == nullptr)
        return;

    actualSampleRate = device->getCurrentSampleRate();
    actualBufferSize = device->getCurrentBufferSizeSamples();
    settings.audioOutputDeviceName = device->getName();
    settings.sampleRate = chooseClosest (device->getAvailableSampleRates(), actualSampleRate, actualSampleRate);
    settings.bufferSize = chooseClosest (device->getAvailableBufferSizes(), actualBufferSize, actualBufferSize);
}

void TinyKeysEngine::persistSettings()
{
    store.save (settings);
}

void TinyKeysEngine::setStatus (juce::String newStatus)
{
    status = std::move (newStatus);
    notifyChanged();
}

void TinyKeysEngine::notifyChanged()
{
    listeners.call ([] (Listener& listener) { listener.engineChanged(); });
}

void TinyKeysEngine::notifyPluginAboutToUnload()
{
    listeners.call ([] (Listener& listener) { listener.pluginAboutToUnload(); });
}

} // namespace tinykeys
