#include "pattern_scheduler.hpp"
#include <cassert>
#include <vector>

using namespace jerzy;

int main() {
    PatternScheduler engine;
    std::vector<Message> messages;
    auto emit = [&](Message m) { messages.push_back(m); };
    Patterns settings{};
    settings[0].steps[0] = 60;
    settings[0].steps[1] = -1;
    settings[0].length = 2;
    settings[0].port = 1;
    settings[0].channel = 1;
    settings[0].velocity = 91;
    settings[1].steps[0] = 48;
    settings[1].length = 3;
    settings[1].channel = 15;
    settings[1].velocity = 75;
    engine.process({true, 0, 0.1, 0, 0}, settings, 2, emit);
    assert(messages.size() == 2);
    assert(messages[0].port == 1 && messages[0].status == 0x91 && messages[0].data1 == 62 && messages[0].data2 == 91);
    assert(messages[1].port == 0 && messages[1].status == 0x9f && messages[1].data1 == 50);
    engine.process({true, 0.1, 0.15, 0, 0}, settings, 2, emit);
    assert(messages.size() == 4 && messages[2].status == 0x81 && messages[3].status == 0x8f);
    engine.process({true, 0.25, 0.25, 0, 0}, settings, 2, emit);
    assert(messages.size() == 4);
    engine.process({true, 0.5, 0.25, 0, 0}, settings, 2, emit);
    assert(messages.size() == 6 && messages[4].status == 0x91);
    engine.process({true, 0.75, 0.1, 0, 0}, settings, 2, emit);
    assert(messages.size() == 7 && messages.back().status == 0x9f);
    settings[1].port = 1;
    engine.process({true, 0.85, 0.10, 0, 1}, settings, 2, emit);
    assert(messages.size() == 8 && messages.back().port == 0 && messages.back().status == 0x8f);
    engine.process({true, 0.95, 0.15, 0, 1}, settings, 2, emit);
    assert(messages.size() == 10 && messages.back().port == 1 && messages.back().status == 0x9f);
    engine.stop(emit);
    assert(messages.size() == 12 && messages.back().status == 0x8f);

    messages.clear();
    settings[1] = settings[0];
    engine.process({true, 0, 0.25, 0, 0}, settings, 0, emit);
    assert(messages.size() == 2 && messages[0].status == 0x91 && messages[1].status == 0x81);
}
