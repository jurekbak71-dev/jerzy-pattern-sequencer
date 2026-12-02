#include "scheduler.hpp"
#include <cassert>
#include <vector>

using namespace jerzy;

int main() {
    Scheduler engine;
    std::vector<Message> messages;
    auto collect = [&](Message m) { messages.push_back(m); };
    Block block{true, 0.0, 0.125, 0.0, 0.0};
    engine.process(block, 0, 90, collect);
    assert(messages.size() == 32);
    for (unsigned channel = 0; channel < 16; ++channel) {
        const auto first = messages[channel * 2];
        const auto second = messages[channel * 2 + 1];
        assert(first.port == channel / 8 && first.status == (0x90 | channel));
        assert(first.data1 + 7 == second.data1 && first.data2 == 90);
    }
    block.position = 0.1249;
    engine.process(block, 0, 90, collect);
    assert(messages.size() == 32);
    block.playing = false;
    engine.process(block, 0, 90, collect);
    assert(messages.size() == 64 && messages.back().status == 0x8f);
    engine.process(block, 0, 90, collect);
    assert(messages.size() == 64);

    messages.clear();
    block = {true, 1.95, 0.1, 0.0, 2.0};
    engine.process(block, 0, 100, collect);
    assert(messages.size() == 32);
    block.position = 0.0499;
    engine.process(block, 0, 100, collect);
    assert(messages.size() == 32);
    block.position = 1.0; // forward locate
    engine.process(block, 0, 100, collect);
    assert(messages.size() == 96 && messages[32].status == 0x80);
    block.position = 1.1;
    block.length = 0.4; // new tempo, longer musical block
    engine.process(block, 0, 100, collect);
    assert(messages.size() == 128 && messages.back().status == 0x8f);

    for (int i = 0; i < 50; ++i) {
        // Exact endpoint: the next call begins on the new cycle.
        messages.clear();
        Scheduler loop;
        loop.process({true, 1.875, 0.125, 0.0, 2.0}, 0, 100, collect);
        loop.process({true, 0.0, 0.125, 0.0, 2.0}, 0, 100, collect);
        assert(messages.size() == 32);
        loop.process({true, 0.125, 0.125, 0.0, 2.0}, 0, 100, collect);
        assert(messages.size() == 32);
    }
}
