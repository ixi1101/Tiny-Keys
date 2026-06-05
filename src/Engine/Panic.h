#pragma once

#include "MidiEventQueue.h"

namespace tinykeys
{

constexpr int panicMidiMessageCount = 16 * (3 + 128);

/** Emits sustain-off, all-notes-off, all-sound-off, and note-off for every channel. */
template <typename Callback>
void forEachPanicPacket (Callback&& callback)
{
    for (int channel = 1; channel <= 16; ++channel)
    {
        callback (MidiPacket::controller (channel, 64, 0));
        callback (MidiPacket::controller (channel, 123, 0));
        callback (MidiPacket::controller (channel, 120, 0));

        for (int note = 0; note < 128; ++note)
            callback (MidiPacket::noteOff (channel, note));
    }
}

} // namespace tinykeys
