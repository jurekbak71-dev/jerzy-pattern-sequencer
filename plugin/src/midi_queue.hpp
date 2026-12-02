#pragma once

#include "scheduler.hpp"

#include <array>
#include <atomic>

namespace jerzy {

// One producer (process), one consumer (ALSA worker). No locks, no allocation.
class MidiQueue {
public:
    bool push(Message message) {
        const auto write = write_.load(std::memory_order_relaxed);
        const auto next = (write + 1) % capacity;
        if (next == read_.load(std::memory_order_acquire)) return false;
        events_[write] = message;
        write_.store(next, std::memory_order_release);
        return true;
    }

    bool pop(Message& message) {
        const auto read = read_.load(std::memory_order_relaxed);
        if (read == write_.load(std::memory_order_acquire)) return false;
        message = events_[read];
        read_.store((read + 1) % capacity, std::memory_order_release);
        return true;
    }

private:
    static constexpr unsigned capacity = 2048;
    std::array<Message, capacity> events_{};
    std::atomic<unsigned> write_{0};
    std::atomic<unsigned> read_{0};
};

}
