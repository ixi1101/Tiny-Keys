#pragma once

#include <vector>

#include "EngineMode.h"

namespace tinykeys
{

enum class TransitionAction
{
    SendPanic,
    FlushMidiQueue,
    CloseMidiInput,
    OpenMidiInput,
    OpenAudioOutput,
    PreparePlugin,
    StopAudioCallback,
    ReleaseAudioOutput,
    PreservePluginState
};

/** Returns the required action order for testable engine mode transitions. */
std::vector<TransitionAction> makeTransitionPlan (EngineMode from,
                                                  EngineMode to,
                                                  bool releaseAudioInSoftStandby);

} // namespace tinykeys
