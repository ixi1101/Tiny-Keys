#pragma once

#include <memory>

#include <juce_gui_extra/juce_gui_extra.h>

#include "App/MenuBarController.h"
#include "App/PluginEditorWindow.h"
#include "App/SettingsWindow.h"
#include "Engine/TinyKeysEngine.h"

namespace tinykeys
{

class TinyKeysApplication final : public juce::JUCEApplication,
                                  private TinyKeysEngine::Listener
{
public:
    TinyKeysApplication() = default;

    const juce::String getApplicationName() override;
    const juce::String getApplicationVersion() override;
    bool moreThanOneInstanceAllowed() override;

    void initialise (const juce::String& commandLine) override;
    void shutdown() override;
    void systemRequestedQuit() override;
    void anotherInstanceStarted (const juce::String& commandLine) override;

private:
    void pluginAboutToUnload() override;
    void showSettings();
    void showPluginEditor();
    void closePluginEditor();

    std::unique_ptr<TinyKeysEngine> engine;
    std::unique_ptr<MenuBarController> menuBar;
    std::unique_ptr<SettingsWindow> settingsWindow;
    std::unique_ptr<PluginEditorWindow> pluginEditorWindow;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TinyKeysApplication)
};

} // namespace tinykeys
