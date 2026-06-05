#include <juce_core/juce_core.h>

#include "Engine/MidiEventQueue.h"
#include "Engine/MidiInputSelection.h"
#include "Engine/Panic.h"
#include "Engine/TransitionPlan.h"
#include "Storage/AppSettings.h"

namespace tinykeys
{

class TinyKeysCoreTests final : public juce::UnitTest
{
public:
    TinyKeysCoreTests()
        : UnitTest ("Tiny Keys core", "TinyKeys")
    {
    }

    void runTest() override
    {
        testCase ("settings round trip", [this]
        {
            const auto root = juce::File::getSpecialLocation (juce::File::tempDirectory)
                .getChildFile ("TinyKeysTests-" + juce::String::toHexString (juce::Random::getSystemRandom().nextInt64()));
            AppSettingsStore store (root);

            AppSettings settings;
            settings.pluginPath = root.getChildFile ("Instrument.vst3");
            settings.pluginIdentifier = "vst3:test";
            settings.pluginName = "Instrument";
            settings.midiInputIdentifier = "midi-id";
            settings.midiInputName = "Controller";
            settings.audioOutputDeviceName = "Output";
            settings.sampleRate = 96000.0;
            settings.bufferSize = 256;
            settings.launchMode = EngineMode::FullStandby;
            settings.releaseAudioInSoftStandby = true;

            store.save (settings);
            const auto loaded = store.load();

            expectEquals (loaded.pluginPath.getFullPathName(), settings.pluginPath.getFullPathName());
            expectEquals (loaded.pluginIdentifier, settings.pluginIdentifier);
            expectEquals (loaded.pluginName, settings.pluginName);
            expectEquals (loaded.midiInputIdentifier, settings.midiInputIdentifier);
            expectEquals (loaded.midiInputName, settings.midiInputName);
            expectEquals (loaded.audioOutputDeviceName, settings.audioOutputDeviceName);
            expectEquals (loaded.sampleRate, settings.sampleRate);
            expectEquals (loaded.bufferSize, settings.bufferSize);
            expect (loaded.launchMode == EngineMode::FullStandby);
            expect (loaded.releaseAudioInSoftStandby);

            root.deleteRecursively();
        });

        testCase ("panic sequence", [this]
        {
            int count = 0;
            MidiPacket first;
            MidiPacket last;

            forEachPanicPacket ([&] (const MidiPacket& packet)
            {
                if (count == 0)
                    first = packet;

                last = packet;
                ++count;
            });

            expectEquals (count, panicMidiMessageCount);
            expectEquals ((int) first.bytes[0], 0xb0);
            expectEquals ((int) first.bytes[1], 64);
            expectEquals ((int) first.bytes[2], 0);
            expectEquals ((int) last.bytes[0], 0x8f);
            expectEquals ((int) last.bytes[1], 127);
            expectEquals ((int) last.bytes[2], 0);
        });

        testCase ("bounded MIDI queue overflow", [this]
        {
            MidiEventQueue<4> queue;
            const auto packet = MidiPacket::noteOff (1, 60);

            expect (queue.push (packet));
            expect (queue.push (packet));
            expect (queue.push (packet));
            expect (! queue.push (packet));
            expectEquals ((int) queue.getDroppedCount(), 1);

            MidiPacket popped;
            expect (queue.pop (popped));
            expectEquals ((int) popped.bytes[1], 60);
        });

        testCase ("MIDI input selection resolves reconnects", [this]
        {
            juce::Array<juce::MidiDeviceInfo> devices;
            devices.add ({ "Controller", "new-id" });
            devices.add ({ "Pad", "pad-id" });

            const auto exact = resolveMidiInputSelection ("new-id", "Controller", devices);
            expect (exact.found);
            expect (! exact.repairedByName);
            expectEquals (exact.device.identifier, juce::String ("new-id"));

            const auto repaired = resolveMidiInputSelection ("old-id", "Controller", devices);
            expect (repaired.found);
            expect (repaired.repairedByName);
            expectEquals (repaired.device.identifier, juce::String ("new-id"));

            devices.add ({ "Controller", "other-controller-id" });

            const auto ambiguous = resolveMidiInputSelection ("old-id", "Controller", devices);
            expect (! ambiguous.found);
            expect (ambiguous.ambiguousName);
        });

        testCase ("transition ordering", [this]
        {
            {
                const auto actions = makeTransitionPlan (EngineMode::Active,
                                                         EngineMode::SoftStandby,
                                                         false);
                const std::vector<TransitionAction> expected {
                    TransitionAction::SendPanic,
                    TransitionAction::FlushMidiQueue,
                    TransitionAction::CloseMidiInput,
                    TransitionAction::PreservePluginState
                };
                expect (actions == expected);
            }

            {
                const auto actions = makeTransitionPlan (EngineMode::Active,
                                                         EngineMode::FullStandby,
                                                         false);
                const std::vector<TransitionAction> expected {
                    TransitionAction::SendPanic,
                    TransitionAction::FlushMidiQueue,
                    TransitionAction::CloseMidiInput,
                    TransitionAction::StopAudioCallback,
                    TransitionAction::ReleaseAudioOutput,
                    TransitionAction::PreservePluginState
                };
                expect (actions == expected);
            }

            {
                const auto actions = makeTransitionPlan (EngineMode::FullStandby,
                                                         EngineMode::Active,
                                                         false);
                const std::vector<TransitionAction> expected {
                    TransitionAction::OpenAudioOutput,
                    TransitionAction::PreparePlugin,
                    TransitionAction::OpenMidiInput
                };
                expect (actions == expected);
            }
        });
    }
};

static TinyKeysCoreTests tinyKeysCoreTests;

} // namespace tinykeys

int main (int argc, char* argv[])
{
    juce::ignoreUnused (argc, argv);

    juce::UnitTestRunner runner;
    runner.setAssertOnFailure (false);
    runner.runTestsInCategory ("TinyKeys");

    int failures = 0;

    for (int i = 0; i < runner.getNumResults(); ++i)
        if (const auto* result = runner.getResult (i))
            failures += result->failures;

    return failures == 0 ? 0 : 1;
}
