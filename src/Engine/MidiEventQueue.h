#pragma once

#include <array>
#include <atomic>
#include <cstdint>

#include <juce_audio_basics/juce_audio_basics.h>

namespace tinykeys
{

struct MidiPacket
{
    std::array<juce::uint8, 3> bytes {};
    juce::uint8 size = 0;
    double timestamp = 0.0;

    static MidiPacket controller (int channel, int controller, int value) noexcept
    {
        MidiPacket packet;
        packet.bytes[0] = (juce::uint8) (0xb0 | ((channel - 1) & 0x0f));
        packet.bytes[1] = (juce::uint8) (controller & 0x7f);
        packet.bytes[2] = (juce::uint8) (value & 0x7f);
        packet.size = 3;
        return packet;
    }

    static MidiPacket noteOff (int channel, int note) noexcept
    {
        MidiPacket packet;
        packet.bytes[0] = (juce::uint8) (0x80 | ((channel - 1) & 0x0f));
        packet.bytes[1] = (juce::uint8) (note & 0x7f);
        packet.bytes[2] = 0;
        packet.size = 3;
        return packet;
    }

    static bool fromMessage (const juce::MidiMessage& message, MidiPacket& packet) noexcept
    {
        const auto size = message.getRawDataSize();

        if (size <= 0 || size > (int) packet.bytes.size())
            return false;

        const auto* data = message.getRawData();

        for (int i = 0; i < size; ++i)
            packet.bytes[(size_t) i] = data[i];

        packet.size = (juce::uint8) size;
        packet.timestamp = message.getTimeStamp();
        return true;
    }
};

template <size_t Capacity>
class MidiEventQueue
{
public:
    static_assert (Capacity > 1, "MidiEventQueue needs at least two slots");

    /** Pushes a packet from the MIDI callback; returns false if queue is full. */
    bool push (const MidiPacket& packet) noexcept
    {
        const auto write = writeIndex.load (std::memory_order_relaxed);
        const auto next = advance (write);

        if (next == readIndex.load (std::memory_order_acquire))
        {
            droppedCount.fetch_add (1, std::memory_order_relaxed);
            return false;
        }

        buffer[write] = packet;
        writeIndex.store (next, std::memory_order_release);
        return true;
    }

    /** Pops a packet for the audio callback; returns false when empty. */
    bool pop (MidiPacket& packet) noexcept
    {
        const auto read = readIndex.load (std::memory_order_relaxed);

        if (read == writeIndex.load (std::memory_order_acquire))
            return false;

        packet = buffer[read];
        readIndex.store (advance (read), std::memory_order_release);
        return true;
    }

    /** Releases all queued MIDI without touching queue storage. */
    void flush() noexcept
    {
        readIndex.store (writeIndex.load (std::memory_order_acquire), std::memory_order_release);
    }

    /** Returns number of packets dropped because queue was full. */
    uint64_t getDroppedCount() const noexcept
    {
        return droppedCount.load (std::memory_order_relaxed);
    }

private:
    static size_t advance (size_t index) noexcept
    {
        return (index + 1) % Capacity;
    }

    std::array<MidiPacket, Capacity> buffer {};
    std::atomic<size_t> readIndex { 0 };
    std::atomic<size_t> writeIndex { 0 };
    std::atomic<uint64_t> droppedCount { 0 };
};

} // namespace tinykeys
