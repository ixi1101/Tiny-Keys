#include "AppSettings.h"

namespace tinykeys
{

namespace
{
constexpr auto* settingsFileName = "settings.xml";
constexpr auto* pluginStateFileName = "plugin-state.bin";

double readDoubleAttribute (const juce::XmlElement& xml, const juce::String& name, double fallback)
{
    return xml.hasAttribute (name) ? xml.getDoubleAttribute (name) : fallback;
}

int readIntAttribute (const juce::XmlElement& xml, const juce::String& name, int fallback)
{
    return xml.hasAttribute (name) ? xml.getIntAttribute (name) : fallback;
}
} // namespace

AppSettingsStore::AppSettingsStore()
    : root (defaultRootDirectory())
{
}

AppSettingsStore::AppSettingsStore (juce::File rootDirectory)
    : root (std::move (rootDirectory))
{
}

AppSettings AppSettingsStore::load() const
{
    AppSettings settings;
    const auto file = root.getChildFile (settingsFileName);

    if (! file.existsAsFile())
        return settings;

    auto xml = juce::XmlDocument::parse (file);

    if (xml == nullptr || ! xml->hasTagName ("TinyKeysSettings"))
        return settings;

    settings.pluginPath = juce::File (xml->getStringAttribute ("pluginPath"));
    settings.pluginIdentifier = xml->getStringAttribute ("pluginIdentifier");
    settings.pluginName = xml->getStringAttribute ("pluginName");
    settings.midiInputIdentifier = xml->getStringAttribute ("midiInputIdentifier");
    settings.midiInputName = xml->getStringAttribute ("midiInputName");
    settings.audioOutputDeviceName = xml->getStringAttribute ("audioOutputDeviceName");
    settings.sampleRate = readDoubleAttribute (*xml, "sampleRate", settings.sampleRate);
    settings.bufferSize = readIntAttribute (*xml, "bufferSize", settings.bufferSize);
    settings.launchMode = engineModeFromString (xml->getStringAttribute ("launchMode", "Active"));
    settings.releaseAudioInSoftStandby = xml->getBoolAttribute ("releaseAudioInSoftStandby",
                                                                settings.releaseAudioInSoftStandby);
    return settings;
}

void AppSettingsStore::save (const AppSettings& settings) const
{
    root.createDirectory();

    juce::XmlElement xml ("TinyKeysSettings");
    xml.setAttribute ("pluginPath", settings.pluginPath.getFullPathName());
    xml.setAttribute ("pluginIdentifier", settings.pluginIdentifier);
    xml.setAttribute ("pluginName", settings.pluginName);
    xml.setAttribute ("midiInputIdentifier", settings.midiInputIdentifier);
    xml.setAttribute ("midiInputName", settings.midiInputName);
    xml.setAttribute ("audioOutputDeviceName", settings.audioOutputDeviceName);
    xml.setAttribute ("sampleRate", settings.sampleRate);
    xml.setAttribute ("bufferSize", settings.bufferSize);
    xml.setAttribute ("launchMode", toDisplayString (settings.launchMode));
    xml.setAttribute ("releaseAudioInSoftStandby", settings.releaseAudioInSoftStandby);
    xml.writeTo (root.getChildFile (settingsFileName));
}

juce::File AppSettingsStore::getPluginStateFile() const
{
    return root.getChildFile (pluginStateFileName);
}

juce::File AppSettingsStore::defaultRootDirectory()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("Application Support")
        .getChildFile ("Tiny Keys");
}

} // namespace tinykeys
