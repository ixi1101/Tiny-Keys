#include "TransitionPlan.h"

namespace tinykeys
{

std::vector<TransitionAction> makeTransitionPlan (EngineMode from,
                                                  EngineMode to,
                                                  bool releaseAudioInSoftStandby)
{
    std::vector<TransitionAction> actions;

    if (from == to)
        return actions;

    const auto leavingRunningMode = from == EngineMode::Active;
    const auto enteringActive = to == EngineMode::Active;

    if (leavingRunningMode || to == EngineMode::Disabled || to == EngineMode::Error)
        actions.push_back (TransitionAction::SendPanic);

    if (leavingRunningMode || to == EngineMode::Disabled || to == EngineMode::Error)
    {
        actions.push_back (TransitionAction::FlushMidiQueue);
        actions.push_back (TransitionAction::CloseMidiInput);
    }

    if (to == EngineMode::FullStandby
        || to == EngineMode::Disabled
        || to == EngineMode::Error
        || (to == EngineMode::SoftStandby && releaseAudioInSoftStandby))
    {
        actions.push_back (TransitionAction::StopAudioCallback);
        actions.push_back (TransitionAction::ReleaseAudioOutput);
    }

    if (to == EngineMode::Disabled
        || to == EngineMode::Error
        || to == EngineMode::FullStandby
        || to == EngineMode::SoftStandby)
    {
        actions.push_back (TransitionAction::PreservePluginState);
    }

    if (enteringActive)
    {
        actions.push_back (TransitionAction::OpenAudioOutput);
        actions.push_back (TransitionAction::PreparePlugin);
        actions.push_back (TransitionAction::OpenMidiInput);
    }

    return actions;
}

} // namespace tinykeys
