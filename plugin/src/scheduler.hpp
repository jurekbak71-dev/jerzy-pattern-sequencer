#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace jerzy {
constexpr int MidiPorts=8, MidiRoutes=MidiPorts*16;

struct Message {
    uint8_t port;
    uint8_t status;
    uint8_t data1;
    uint8_t data2;
};

struct Block {
    bool playing;
    double position;
    double length;
    double loopStart;
    double loopEnd;
};

class TransportWindow {
public:
    void clear() { playing_ = false; }

    template<class Span, class Release>
    void process(Block block, Span span, Release release) {
        if (!block.playing || !std::isfinite(block.position) || block.position < 0 ||
            block.position > 1e8 || !(block.length > 0 && block.length <= 0.5)) {
            clear();
            release();
            return;
        }

        // Carry the previous block end through small host jitter. A larger
        // discontinuity releases notes and reanchors to the new host position.
        constexpr double tolerance = 0.002;
        const double loopLength = block.loopEnd - block.loopStart;
        const bool cycling = std::isfinite(loopLength) && loopLength >= 0.5 &&
                             block.position >= block.loopStart && block.position < block.loopEnd;
        const bool wrapped = cycling && playing_ && end_ >= block.loopEnd - 1e-10 &&
                             block.position < block.loopStart + 0.5;
        const double difference = block.position - end_;
        if (!playing_ || wrapped || difference < -0.2 || difference > tolerance) {
            clear();
            release();
            end_ = block.position;
        }
        playing_ = true;
        const double end = block.position + block.length;
        if (cycling && end >= block.loopEnd - 1e-10 && end_ < block.loopEnd) {
            span(end_, block.loopEnd);
            release();
            end_ = block.loopStart;
            const double remainder = std::max(0.0, end - block.loopEnd);
            span(end_, end_ + remainder);
            end_ += remainder;
        } else if (end > end_) {
            span(end_, end);
            end_ = end;
        }
    }

private:
    bool playing_ = false;
    double end_ = 0;
};

class Scheduler {
public:
    template<class Emit>
    void stop(Emit emit) {
        release(emit);
        clock_.clear();
    }

    template<class Emit>
    void process(Block block, int transpose, int velocity, Emit emit) {
        clock_.process(block, [&](double from, double to) { span(from, to, transpose, velocity, emit); },
                       [&] { release(emit); });
    }

private:
    template<class Emit>
    void release(Emit emit) {
        if (!voiceActive_) return;
        notes(false, emit);
        voiceActive_ = false;
    }

    template<class Emit>
    void span(double begin, double end, int transpose, int velocity, Emit emit) {
        const double beat = std::floor(begin);
        constexpr double gate = 0.375;
        if (begin <= beat + gate && beat + gate < end && voiceActive_) {
            notes(false, emit);
            voiceActive_ = false;
        }
        const double onset = std::ceil(begin);
        if (onset >= end) return;
        if (voiceActive_) notes(false, emit);
        root_ = 36 + (static_cast<int>(onset) % 4) * 2 + std::clamp(transpose, -12, 12);
        velocity_ = std::clamp(velocity, 1, 127);
        notes(true, emit);
        voiceActive_ = true;
        if (onset + gate < end) {
            notes(false, emit);
            voiceActive_ = false;
        }
    }

    template<class Emit>
    void notes(bool on, Emit emit) const {
        for (int channel = 0; channel < 16; ++channel) {
            const auto port = static_cast<uint8_t>(channel / 8);
            const auto status = static_cast<uint8_t>((on ? 0x90 : 0x80) | channel);
            const auto pitch = static_cast<uint8_t>(root_ + channel * 2);
            const auto velocity = static_cast<uint8_t>(on ? velocity_ : 0);
            emit({port, status, pitch, velocity});
            emit({port, status, static_cast<uint8_t>(pitch + 7), velocity});
        }
    }

    TransportWindow clock_;
    bool voiceActive_ = false;
    int root_ = 36;
    int velocity_ = 90;
};

}
