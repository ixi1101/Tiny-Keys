#pragma once

#include <functional>
#include <memory>

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>

namespace tinykeys
{

class PluginEditorWindow final : public juce::DocumentWindow
{
public:
    /** Owns and displays a plugin editor component. */
    explicit PluginEditorWindow (std::unique_ptr<juce::AudioProcessorEditor> editor);

    std::function<void()> onClose;

    void closeButtonPressed() override;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditorWindow)
};

} // namespace tinykeys
