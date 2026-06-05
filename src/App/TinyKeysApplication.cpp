#include "TinyKeysApplication.h"

#include "MenuBarController.h"
#include "PluginEditorWindow.h"
#include "SettingsWindow.h"

namespace tinykeys
{

const juce::String TinyKeysApplication::getApplicationName()
{
    return "Tiny Keys";
}

const juce::String TinyKeysApplication::getApplicationVersion()
{
    return JUCE_APPLICATION_VERSION_STRING;
}

bool TinyKeysApplication::moreThanOneInstanceAllowed()
{
    return false;
}

void TinyKeysApplication::initialise (const juce::String&)
{
    engine = std::make_unique<TinyKeysEngine>();
    engine->addListener (*this);
    engine->start();

    menuBar = std::make_unique<MenuBarController> (*engine,
                                                   [this] { showSettings(); },
                                                   [this] { showPluginEditor(); },
                                                   [this] { systemRequestedQuit(); });
}

void TinyKeysApplication::shutdown()
{
    closePluginEditor();
    settingsWindow.reset();
    menuBar.reset();

    if (engine != nullptr)
    {
        engine->removeListener (*this);
        engine->shutdown();
        engine.reset();
    }
}

void TinyKeysApplication::systemRequestedQuit()
{
    quit();
}

void TinyKeysApplication::anotherInstanceStarted (const juce::String&)
{
}

void TinyKeysApplication::pluginAboutToUnload()
{
    closePluginEditor();
}

void TinyKeysApplication::showSettings()
{
    if (settingsWindow == nullptr)
    {
        settingsWindow = std::make_unique<SettingsWindow> (*engine);
        settingsWindow->onClose = [this]
        {
            settingsWindow.reset();
        };
    }

    settingsWindow->setVisible (true);
    settingsWindow->toFront (true);
}

void TinyKeysApplication::showPluginEditor()
{
    if (pluginEditorWindow != nullptr)
    {
        pluginEditorWindow->toFront (true);
        return;
    }

    auto editor = engine->createPluginEditor();

    if (editor == nullptr)
        return;

    pluginEditorWindow = std::make_unique<PluginEditorWindow> (std::move (editor));
    pluginEditorWindow->onClose = [this]
    {
        closePluginEditor();
    };
    pluginEditorWindow->setVisible (true);
    pluginEditorWindow->toFront (true);
}

void TinyKeysApplication::closePluginEditor()
{
    pluginEditorWindow.reset();
}

} // namespace tinykeys
