#include "midi_queue.hpp"

#include <cassert>
#include <thread>

using namespace jerzy;

static Message messageFor(unsigned n) {
    return {static_cast<uint8_t>((n >> 15) & 1), static_cast<uint8_t>(0x90 | ((n >> 14) & 15)),
            static_cast<uint8_t>((n >> 7) & 127), static_cast<uint8_t>(n & 127)};
}

int main() {
    MidiQueue queue;
    Message result{};
    assert(!queue.pop(result));
    for (unsigned i = 0; i < 2047; ++i) assert(queue.push(messageFor(i)));
    assert(!queue.push(messageFor(2047)));
    for (unsigned i = 0; i < 2047; ++i) {
        assert(queue.pop(result));
        assert(result.data2 == (i & 127));
    }
    assert(!queue.pop(result));

    constexpr unsigned count = 500000;
    std::thread producer([&] {
        for (unsigned n = 0; n < count; ++n) {
            while (!queue.push(messageFor(n))) std::this_thread::yield();
        }
    });
    for (unsigned n = 0; n < count; ++n) {
        while (!queue.pop(result)) std::this_thread::yield();
        const auto expected = messageFor(n);
        assert(result.port == expected.port && result.status == expected.status &&
               result.data1 == expected.data1 && result.data2 == expected.data2);
    }
    producer.join();
    assert(!queue.pop(result));
}
