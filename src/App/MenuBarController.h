#pragma once

#include <functional>
#include <memory>

#include <juce_gui_extra/juce_gui_extra.h>

#include "Engine/TinyKeysEngine.h"

namespace tinykeys
{

enum class MenuCommand
{
    SetActive = 1,
    SetSoftStandby,
    SetFullStandby,
    ShowPluginEditor,
    Panic,
    Settings,
    Quit
};

class MenuBarController final : private TinyKeysEngine::Listener
{
public:
    /** Creates the status item and hooks menu actions to app callbacks. */
    MenuBarController (TinyKeysEngine& engine,
                       std::function<void()> showSettings,
                       std::function<void()> showPluginEditor,
                       std::function<void()> quit);

    ~MenuBarController() override;

    /** Runs a command selected from the native menu. */
    void handleCommand (MenuCommand command);

private:
    struct Impl;

    void engineChanged() override;
    void refreshMenu();

    TinyKeysEngine& engine;
    std::function<void()> showSettingsCallback;
    std::function<void()> showPluginEditorCallback;
    std::function<void()> quitCallback;
    std::unique_ptr<Impl> impl;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MenuBarController)
};

} // namespace tinykeys
