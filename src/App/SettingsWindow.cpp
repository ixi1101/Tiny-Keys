#include "SettingsWindow.h"

#include "LaunchAtLogin.h"

namespace tinykeys
{

class SettingsWindow::Content final : public juce::Component,
                                      private juce::ComboBox::Listener,
                                      private TinyKeysEngine::Listener
{
public:
    explicit Content (TinyKeysEngine& engineIn)
        : engine (engineIn)
    {
        addAndMakeVisible (pluginTitle);
        addAndMakeVisible (pluginButton);
        addAndMakeVisible (midiTitle);
        addAndMakeVisible (midiInput);
        addAndMakeVisible (audioTitle);
        addAndMakeVisible (audioOutput);
        addAndMakeVisible (sampleRateTitle);
        addAndMakeVisible (sampleRate);
        addAndMakeVisible (bufferSizeTitle);
        addAndMakeVisible (bufferSize);
        addAndMakeVisible (launchModeTitle);
        addAndMakeVisible (launchMode);
        addAndMakeVisible (launchAtLogin);
        addAndMakeVisible (releaseAudioInSoftStandby);
        addAndMakeVisible (status);

        pluginTitle.setText ("Plugin", juce::dontSendNotification);
        midiTitle.setText ("MIDI input", juce::dontSendNotification);
        audioTitle.setText ("Audio output", juce::dontSendNotification);
        sampleRateTitle.setText ("Sample rate", juce::dontSendNotification);
        bufferSizeTitle.setText ("Buffer size", juce::dontSendNotification);
        launchModeTitle.setText ("Default launch mode", juce::dontSendNotification);

        pluginButton.onClick = [this] { choosePlugin(); };
        releaseAudioInSoftStandby.onClick = [this]
        {
            engine.setReleaseAudioInSoftStandby (releaseAudioInSoftStandby.getToggleState());
        };
        launchAtLogin.onClick = [this]
        {
            juce::String errorMessage;

            if (! LaunchAtLogin::setEnabled (launchAtLogin.getToggleState(), errorMessage))
            {
                refresh();
                juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon,
                                                        "Launch at Login",
                                                        errorMessage);
            }
        };

        midiInput.addListener (this);
        audioOutput.addListener (this);
        sampleRate.addListener (this);
        bufferSize.addListener (this);
        launchMode.addListener (this);

        engine.addListener (*this);
        refresh();
    }

    ~Content() override
    {
        engine.removeListener (*this);
    }

    void resized() override
    {
        auto bounds = getLocalBounds().reduced (18);
        auto row = bounds.removeFromTop (32);
        layoutRow (row, pluginTitle, pluginButton);
        bounds.removeFromTop (8);
        row = bounds.removeFromTop (32);
        layoutRow (row, midiTitle, midiInput);
        bounds.removeFromTop (8);
        row = bounds.removeFromTop (32);
        layoutRow (row, audioTitle, audioOutput);
        bounds.removeFromTop (8);
        row = bounds.removeFromTop (32);
        layoutRow (row, sampleRateTitle, sampleRate);
        bounds.removeFromTop (8);
        row = bounds.removeFromTop (32);
        layoutRow (row, bufferSizeTitle, bufferSize);
        bounds.removeFromTop (8);
        row = bounds.removeFromTop (32);
        layoutRow (row, launchModeTitle, launchMode);
        bounds.removeFromTop (12);
        launchAtLogin.setBounds (bounds.removeFromTop (28));
        bounds.removeFromTop (8);
        releaseAudioInSoftStandby.setBounds (bounds.removeFromTop (28));
        bounds.removeFromTop (12);
        status.setBounds (bounds.removeFromTop (48));
    }

private:
    void layoutRow (juce::Rectangle<int> row, juce::Component& title, juce::Component& control)
    {
        title.setBounds (row.removeFromLeft (150));
        control.setBounds (row);
    }

    void comboBoxChanged (juce::ComboBox* combo) override
    {
        if (refreshing)
            return;

        if (combo == &midiInput)
        {
            const auto id = midiInput.getSelectedId();

            if (id <= 1)
                engine.clearMidiInput();
            else if (juce::isPositiveAndBelow (id - 2, midiDevices.size()))
                engine.setMidiInput (midiDevices.getReference (id - 2));
        }
        else if (combo == &audioOutput)
        {
            const auto id = audioOutput.getSelectedId();
            engine.setAudioOutputDeviceName (id <= 1 ? juce::String() : audioOutput.getText());
        }
        else if (combo == &sampleRate)
        {
            const auto id = sampleRate.getSelectedId();

            if (juce::isPositiveAndBelow (id - 1, sampleRates.size()))
                engine.setSampleRate (sampleRates[id - 1]);
        }
        else if (combo == &bufferSize)
        {
            const auto id = bufferSize.getSelectedId();

            if (juce::isPositiveAndBelow (id - 1, bufferSizes.size()))
                engine.setBufferSize (bufferSizes[id - 1]);
        }
        else if (combo == &launchMode)
        {
            switch (launchMode.getSelectedId())
            {
                case 1: engine.setLaunchMode (EngineMode::Active); break;
                case 2: engine.setLaunchMode (EngineMode::SoftStandby); break;
                case 3: engine.setLaunchMode (EngineMode::FullStandby); break;
                default: break;
            }
        }
    }

    void engineChanged() override
    {
        refresh();
    }

    void choosePlugin()
    {
        const auto initialDirectory = getInitialPluginDirectory();
        chooser = std::make_unique<juce::FileChooser> ("Choose a VST3 instrument",
                                                       initialDirectory,
                                                       "*.vst3");

        constexpr auto flags = juce::FileBrowserComponent::openMode
                             | juce::FileBrowserComponent::canSelectFiles
                             | juce::FileBrowserComponent::canSelectDirectories;

        chooser->launchAsync (flags, [this] (const juce::FileChooser& fileChooser)
        {
            const auto file = fileChooser.getResult();

            if (file.exists())
                engine.setPluginPath (file);

            chooser.reset();
        });
    }

    juce::File getInitialPluginDirectory() const
    {
        const auto selectedPlugin = engine.getSettings().pluginPath;

        if (selectedPlugin.exists())
            return selectedPlugin.getParentDirectory();

        const auto systemVST3 = juce::File ("/Library/Audio/Plug-Ins/VST3");

        if (systemVST3.isDirectory())
            return systemVST3;

        const auto userVST3 = juce::File::getSpecialLocation (juce::File::userHomeDirectory)
            .getChildFile ("Library")
            .getChildFile ("Audio")
            .getChildFile ("Plug-Ins")
            .getChildFile ("VST3");

        return userVST3.isDirectory() ? userVST3 : juce::File();
    }

    void refresh()
    {
        const juce::ScopedValueSetter<bool> guard (refreshing, true);
        const auto settings = engine.getSettings();
        const auto snapshot = engine.getSnapshot();

        pluginButton.setButtonText (settings.pluginPath.exists()
                                        ? settings.pluginPath.getFileName()
                                        : "Choose VST3...");

        midiDevices = engine.getAvailableMidiInputs();
        midiInput.clear (juce::dontSendNotification);
        midiInput.addItem ("None", 1);
        auto selectedMidiId = 1;

        for (int i = 0; i < midiDevices.size(); ++i)
        {
            const auto id = i + 2;
            const auto& device = midiDevices.getReference (i);
            midiInput.addItem (device.name, id);

            if (device.identifier == settings.midiInputIdentifier)
                selectedMidiId = id;
        }

        midiInput.setSelectedId (selectedMidiId, juce::dontSendNotification);

        const auto audioNames = engine.getAvailableAudioOutputDeviceNames();
        audioOutput.clear (juce::dontSendNotification);
        audioOutput.addItem ("System Default", 1);
        auto selectedAudioId = 1;

        for (int i = 0; i < audioNames.size(); ++i)
        {
            const auto id = i + 2;
            audioOutput.addItem (audioNames[i], id);

            if (audioNames[i] == settings.audioOutputDeviceName)
                selectedAudioId = id;
        }

        audioOutput.setSelectedId (selectedAudioId, juce::dontSendNotification);

        sampleRates = engine.getAvailableSampleRates();
        sampleRate.clear (juce::dontSendNotification);
        auto selectedSampleRateId = 0;

        for (int i = 0; i < sampleRates.size(); ++i)
        {
            const auto id = i + 1;
            sampleRate.addItem (juce::String (sampleRates[i], 0), id);

            if (juce::approximatelyEqual (sampleRates[i], settings.sampleRate))
                selectedSampleRateId = id;
        }

        sampleRate.setSelectedId (selectedSampleRateId, juce::dontSendNotification);

        bufferSizes = engine.getAvailableBufferSizes();
        bufferSize.clear (juce::dontSendNotification);
        auto selectedBufferSizeId = 0;

        for (int i = 0; i < bufferSizes.size(); ++i)
        {
            const auto id = i + 1;
            bufferSize.addItem (juce::String (bufferSizes[i]), id);

            if (bufferSizes[i] == settings.bufferSize)
                selectedBufferSizeId = id;
        }

        bufferSize.setSelectedId (selectedBufferSizeId, juce::dontSendNotification);

        launchMode.clear (juce::dontSendNotification);
        launchMode.addItem ("Active", 1);
        launchMode.addItem ("Soft Standby", 2);
        launchMode.addItem ("Full Standby", 3);
        launchMode.setSelectedId (settings.launchMode == EngineMode::Active ? 1
                                : settings.launchMode == EngineMode::SoftStandby ? 2
                                : 3,
                                  juce::dontSendNotification);

        releaseAudioInSoftStandby.setButtonText ("Release audio in Soft Standby");
        releaseAudioInSoftStandby.setToggleState (settings.releaseAudioInSoftStandby, juce::dontSendNotification);

        const auto loginStatus = LaunchAtLogin::getStatus();
        launchAtLogin.setButtonText ("Launch Tiny Keys at Login");
        launchAtLogin.setToggleState (loginStatus.enabledForThisApp, juce::dontSendNotification);
        launchAtLogin.setTooltip (loginStatus.detail);

        status.setText (snapshot.status, juce::dontSendNotification);
    }

    TinyKeysEngine& engine;
    juce::Label pluginTitle;
    juce::TextButton pluginButton;
    juce::Label midiTitle;
    juce::ComboBox midiInput;
    juce::Label audioTitle;
    juce::ComboBox audioOutput;
    juce::Label sampleRateTitle;
    juce::ComboBox sampleRate;
    juce::Label bufferSizeTitle;
    juce::ComboBox bufferSize;
    juce::Label launchModeTitle;
    juce::ComboBox launchMode;
    juce::ToggleButton launchAtLogin;
    juce::ToggleButton releaseAudioInSoftStandby;
    juce::Label status;
    juce::Array<juce::MidiDeviceInfo> midiDevices;
    juce::Array<double> sampleRates;
    juce::Array<int> bufferSizes;
    std::unique_ptr<juce::FileChooser> chooser;
    bool refreshing = false;
};

SettingsWindow::SettingsWindow (TinyKeysEngine& engine)
    : DocumentWindow ("Tiny Keys Settings",
                      juce::Colour::fromRGB (31, 33, 36),
                      juce::DocumentWindow::closeButton)
{
    setUsingNativeTitleBar (true);
    setResizable (false, false);
    setContentOwned (new Content (engine), true);
    centreWithSize (520, 376);
}

SettingsWindow::~SettingsWindow() = default;

void SettingsWindow::closeButtonPressed()
{
    if (onClose != nullptr)
        onClose();
}

} // namespace tinykeys
