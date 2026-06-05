#include "MidiInputSelection.h"

namespace tinykeys
{

MidiInputSelectionResult resolveMidiInputSelection (const juce::String& selectedIdentifier,
                                                    const juce::String& selectedName,
                                                    const juce::Array<juce::MidiDeviceInfo>& availableDevices)
{
    MidiInputSelectionResult result;

    if (selectedIdentifier.isNotEmpty())
    {
        for (const auto& device : availableDevices)
        {
            if (device.identifier == selectedIdentifier)
            {
                result.device = device;
                result.found = true;
                return result;
            }
        }
    }

    if (selectedName.isEmpty())
        return result;

    int nameMatchCount = 0;

    for (const auto& device : availableDevices)
    {
        if (device.name == selectedName)
        {
            result.device = device;
            ++nameMatchCount;
        }
    }

    if (nameMatchCount == 1)
    {
        result.found = true;
        result.repairedByName = selectedIdentifier.isNotEmpty()
                                && result.device.identifier != selectedIdentifier;
        return result;
    }

    result.device = {};
    result.ambiguousName = nameMatchCount > 1;
    return result;
}

} // namespace tinykeys
