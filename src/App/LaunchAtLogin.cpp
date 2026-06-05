#include "LaunchAtLogin.h"

#include <unistd.h>

namespace tinykeys::LaunchAtLogin
{

namespace
{
constexpr auto* launchAgentLabel = "com.tinykeys.TinyKeys";
constexpr auto* launchAgentFileName = "com.tinykeys.TinyKeys.plist";

juce::File getCurrentAppBundle()
{
    auto file = juce::File::getSpecialLocation (juce::File::currentApplicationFile);

    for (int depth = 0; depth < 8 && file.getFullPathName().isNotEmpty(); ++depth)
    {
        if (file.getFileExtension().equalsIgnoreCase (".app"))
            return file;

        const auto parent = file.getParentDirectory();

        if (parent == file)
            break;

        file = parent;
    }

    return {};
}

void addKey (juce::XmlElement& dict, const juce::String& key)
{
    dict.createNewChildElement ("key")->addTextElement (key);
}

void addString (juce::XmlElement& dict, const juce::String& key, const juce::String& value)
{
    addKey (dict, key);
    dict.createNewChildElement ("string")->addTextElement (value);
}

void addBool (juce::XmlElement& dict, const juce::String& key, bool value)
{
    addKey (dict, key);
    dict.createNewChildElement (value ? "true" : "false");
}

std::unique_ptr<juce::XmlElement> createLaunchAgentPlist (const juce::File& appBundle)
{
    auto plist = std::make_unique<juce::XmlElement> ("plist");
    plist->setAttribute ("version", "1.0");

    auto* dict = plist->createNewChildElement ("dict");
    addString (*dict, "Label", launchAgentLabel);
    addKey (*dict, "ProgramArguments");

    auto* args = dict->createNewChildElement ("array");
    args->createNewChildElement ("string")->addTextElement ("/usr/bin/open");
    args->createNewChildElement ("string")->addTextElement ("-gj");
    args->createNewChildElement ("string")->addTextElement (appBundle.getFullPathName());

    addBool (*dict, "RunAtLoad", true);
    addString (*dict, "LimitLoadToSessionType", "Aqua");

    return plist;
}

juce::String getLaunchctlDomain()
{
    return "gui/" + juce::String (static_cast<int> (getuid()));
}

bool runLaunchctl (juce::StringArray arguments, juce::String& errorMessage, bool allowFailure)
{
    arguments.insert (0, "/bin/launchctl");

    juce::ChildProcess process;

    if (! process.start (arguments))
    {
        errorMessage = "Could not start /bin/launchctl.";
        return false;
    }

    const auto output = process.readAllProcessOutput().trim();
    const auto exitCode = process.getExitCode();

    if (exitCode == 0 || allowFailure)
        return true;

    errorMessage = "launchctl failed";

    if (output.isNotEmpty())
        errorMessage += ": " + output;

    return false;
}

juce::String findConfiguredAppPath (const juce::XmlElement& plist)
{
    const auto* dict = plist.getChildByName ("dict");

    if (dict == nullptr)
        return {};

    for (auto* child = dict->getFirstChildElement(); child != nullptr; child = child->getNextElement())
    {
        if (! child->hasTagName ("key") || child->getAllSubText().trim() != "ProgramArguments")
            continue;

        const auto* args = child->getNextElement();

        if (args == nullptr || ! args->hasTagName ("array"))
            return {};

        for (auto* arg = args->getFirstChildElement(); arg != nullptr; arg = arg->getNextElement())
        {
            const auto value = arg->getAllSubText().trim();

            if (value.endsWithIgnoreCase (".app"))
                return value;
        }
    }

    return {};
}

} // namespace

juce::File getLaunchAgentFile()
{
    return juce::File::getSpecialLocation (juce::File::userHomeDirectory)
        .getChildFile ("Library")
        .getChildFile ("LaunchAgents")
        .getChildFile (launchAgentFileName);
}

Status getStatus()
{
    Status status;
    const auto agentFile = getLaunchAgentFile();

    if (! agentFile.existsAsFile())
    {
        status.detail = "Launch at Login is off.";
        return status;
    }

    status.enabled = true;

    const auto appBundle = getCurrentAppBundle();
    const auto xml = juce::XmlDocument::parse (agentFile);

    if (xml == nullptr || ! xml->hasTagName ("plist"))
    {
        status.detail = "LaunchAgent exists but is not readable.";
        return status;
    }

    const auto configuredPath = findConfiguredAppPath (*xml);
    status.enabledForThisApp = appBundle.exists() && configuredPath == appBundle.getFullPathName();
    status.detail = status.enabledForThisApp
                        ? "Launch at Login is on."
                        : "LaunchAgent points at another Tiny Keys app copy.";
    return status;
}

bool setEnabled (bool shouldEnable, juce::String& errorMessage)
{
    errorMessage.clear();
    const auto agentFile = getLaunchAgentFile();

    if (! shouldEnable)
    {
        juce::String ignoredError;
        runLaunchctl ({ "bootout", getLaunchctlDomain(), agentFile.getFullPathName() }, ignoredError, true);

        if (! agentFile.exists())
            return true;

        if (agentFile.deleteFile())
            return true;

        errorMessage = "Could not delete " + agentFile.getFullPathName();
        return false;
    }

    const auto appBundle = getCurrentAppBundle();

    if (! appBundle.exists() || ! appBundle.getFileExtension().equalsIgnoreCase (".app"))
    {
        errorMessage = "Tiny Keys is not running from an app bundle.";
        return false;
    }

    const auto directory = agentFile.getParentDirectory();

    if (! directory.createDirectory())
    {
        errorMessage = "Could not create " + directory.getFullPathName();
        return false;
    }

    const auto plist = createLaunchAgentPlist (appBundle);

    if (! plist->writeTo (agentFile))
    {
        errorMessage = "Could not write " + agentFile.getFullPathName();
        return false;
    }

    juce::String ignoredError;
    runLaunchctl ({ "bootout", getLaunchctlDomain(), agentFile.getFullPathName() }, ignoredError, true);

    if (runLaunchctl ({ "bootstrap", getLaunchctlDomain(), agentFile.getFullPathName() }, errorMessage, false))
        return true;

    errorMessage = "LaunchAgent file was written, but " + errorMessage;
    return false;
}

} // namespace tinykeys::LaunchAtLogin
