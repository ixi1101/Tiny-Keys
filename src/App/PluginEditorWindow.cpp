#include "PluginEditorWindow.h"

namespace tinykeys
{

PluginEditorWindow::PluginEditorWindow (std::unique_ptr<juce::AudioProcessorEditor> editor)
    : DocumentWindow ("Plugin Editor",
                      juce::Colours::black,
                      juce::DocumentWindow::closeButton | juce::DocumentWindow::minimiseButton)
{
    jassert (editor != nullptr);
    setUsingNativeTitleBar (true);
    setResizable (true, false);

    const auto width = juce::jmax (editor->getWidth(), 480);
    const auto height = juce::jmax (editor->getHeight(), 320);
    setContentOwned (editor.release(), true);
    centreWithSize (width, height);
}

void PluginEditorWindow::closeButtonPressed()
{
    if (onClose != nullptr)
        onClose();
}

} // namespace tinykeys
