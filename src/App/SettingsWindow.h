#pragma once

#include <functional>
#include <memory>

#include <juce_gui_extra/juce_gui_extra.h>

#include "Engine/TinyKeysEngine.h"

namespace tinykeys
{

class SettingsWindow final : public juce::DocumentWindow
{
public:
    /** Creates the settings window for one TinyKeysEngine. */
    explicit SettingsWindow (TinyKeysEngine& engine);

    ~SettingsWindow() override;

    std::function<void()> onClose;

    void closeButtonPressed() override;

private:
    class Content;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SettingsWindow)
};

} // namespace tinykeys
