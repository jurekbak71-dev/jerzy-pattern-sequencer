#pragma once

#include "scheduler.hpp"

#include <array>

namespace jerzy {

struct Pattern {
    static constexpr int stepCount = 8;
    std::array<int, stepCount> steps{-1, -1, -1, -1, -1, -1, -1, -1};
    int length = stepCount;
    uint8_t port = 0;
    uint8_t channel = 0;
    uint8_t velocity = 90;
};

using Patterns = std::array<Pattern, 2>;

class PatternScheduler {
public:
    template<class Emit>
    void stop(Emit emit) {
        releaseAll(emit);
        clock_.clear();
    }

    template<class Emit>
    void process(Block block, const Patterns& patterns, int transpose, Emit emit) {
        for (size_t i = 0; i < voices_.size(); ++i) {
            const auto& pattern = patterns[i];
            const auto& voice = voices_[i];
            if (voice.active && (voice.note.port != pattern.port || (voice.note.status & 15) != pattern.channel)) {
                release(i, emit);
            }
        }
        clock_.process(block, [&](double from, double to) { span(from, to, patterns, transpose, emit); },
                       [&] { releaseAll(emit); });
    }

private:
    struct Voice {
        Message note{};
        double end = 0;
        bool active = false;
    };

    static bool sameKey(const Message& a, const Message& b) {
        return a.port == b.port && a.status == b.status && a.data1 == b.data1;
    }

    template<class Emit>
    void release(size_t i, Emit emit) {
        auto& voice = voices_[i];
        if (!voice.active) return;
        voice.active = false;
        const auto& other = voices_[1 - i];
        if (other.active && sameKey(voice.note, other.note)) return;
        auto event = voice.note;
        event.status &= 0x8f;
        event.data2 = 0;
        emit(event);
    }

    template<class Emit>
    void releaseAll(Emit emit) {
        for (size_t i = 0; i < voices_.size(); ++i) release(i, emit);
    }

    template<class Emit>
    void releaseBefore(double limit, Emit emit) {
        for (size_t i = 0; i < voices_.size(); ++i) {
            if (voices_[i].active && voices_[i].end < limit) release(i, emit);
        }
    }

    template<class Emit>
    void span(double from, double to, const Patterns& patterns, int transpose, Emit emit) {
        constexpr double step = 0.25;
        constexpr double gate = 0.1875;
        for (auto index = static_cast<int64_t>(std::ceil(from / step)); index * step < to; ++index) {
            const double onset = index * step;
            releaseBefore(onset, emit);
            for (size_t i = 0; i < voices_.size(); ++i) {
                const auto& pattern = patterns[i];
                const int pitch = pattern.steps[index % std::clamp(pattern.length, 1, Pattern::stepCount)];
                if (pitch < 0) continue;
                Message note{pattern.port, static_cast<uint8_t>(0x90 | pattern.channel),
                             static_cast<uint8_t>(std::clamp(pitch + transpose, 0, 127)), pattern.velocity};
                const auto& other = voices_[1 - i];
                if (!other.active || !sameKey(note, other.note)) emit(note);
                voices_[i] = {note, onset + gate, true};
            }
        }
        releaseBefore(to, emit);
    }

    TransportWindow clock_;
    std::array<Voice, 2> voices_{};
};

}
