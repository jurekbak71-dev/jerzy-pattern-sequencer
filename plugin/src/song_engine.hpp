#pragma once
#include "scheduler.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <vector>
namespace jerzy {
struct SongNote { int start, length, pitch, velocity; };
struct SongPattern {
    uint32_t id = 0;
    char name[33]{};
    int length = 16, port = 0, channel = 0;
    std::vector<SongNote> notes;
};
struct SongClip { uint32_t id, pattern; int start, length, lane; };
struct SongEvent { double time; bool on; Message midi; };
class Song {
public:
    uint32_t createPattern(const char* name, int length, int port, int channel) {
        if (patterns_.size() >= 256 || !name || length < 1 || length > 256 || port < 0 || port > 1 || channel < 0 || channel > 15) return 0;
        SongPattern pattern;
        pattern.id = nextId_++;
        std::strncpy(pattern.name, name, 32);
        pattern.length = length; pattern.port = port; pattern.channel = channel;
        patterns_.push_back(pattern);
        return pattern.id;
    }
    bool addNote(uint32_t id, int start, int length, int pitch, int velocity) {
        auto* p = find(id);
        if (!p || p->notes.size() >= 4096 || start < 0 || length < 1 || start + length > p->length ||
            pitch < 0 || pitch > 127 || velocity < 1 || velocity > 127) return false;
        p->notes.push_back({start, length, pitch, velocity});
        return true;
    }
    uint32_t place(uint32_t pattern, int start, int length, int lane) {
        if (!find(pattern) || clips_.size() >= 1024 || start < 0 || length < 1 || start + length > 4096 || lane < 0 || lane > 15) return 0;
        uint32_t id = nextId_++;
        clips_.push_back({id, pattern, start, length, lane});
        return id;
    }
    uint32_t makeUnique(uint32_t clipId) {
        auto clip = std::find_if(clips_.begin(), clips_.end(), [=](const SongClip& c) { return c.id == clipId; });
        if (clip == clips_.end() || patterns_.size() >= 256) return 0;
        SongPattern* original = find(clip->pattern);
        SongPattern copy = *original;
        copy.id = nextId_++;
        patterns_.push_back(copy);
        clip->pattern = copy.id;
        return copy.id;
    }
    const SongPattern& pattern(uint32_t clipId) const {
        auto clip = std::find_if(clips_.begin(), clips_.end(), [=](const SongClip& c) { return c.id == clipId; });
        return *find(clip->pattern);
    }
    std::vector<SongEvent> events(double begin, double end) const {
        std::vector<SongEvent> result;
        for (const auto& clip : clips_) {
            const auto* p = find(clip.pattern);
            if (!p || clip.start >= end || clip.start + clip.length <= begin) continue;
            const int first = std::max(0, static_cast<int>((begin - clip.start) / p->length) - 1);
            for (int base = clip.start + first * p->length; base < clip.start + clip.length && base < end; base += p->length) {
                for (const auto& note : p->notes) {
                    const double on = base + note.start;
                    const double off = std::min<double>(on + note.length, clip.start + clip.length);
                    if (on >= off || off <= begin || on >= end) continue;
                    Message midi{static_cast<uint8_t>(p->port), static_cast<uint8_t>(0x90 | p->channel),
                                 static_cast<uint8_t>(note.pitch), static_cast<uint8_t>(note.velocity)};
                    if (on >= begin) result.push_back({on, true, midi});
                    if (off >= begin && off < end) result.push_back({off, false, midi});
                }
            }
        }
        std::sort(result.begin(), result.end(), [](const SongEvent& a, const SongEvent& b) {
            return a.time < b.time || (a.time == b.time && !a.on && b.on);
        });
        return result;
    }
private:
    SongPattern* find(uint32_t id) { for (auto& p : patterns_) if (p.id == id) return &p; return nullptr; }
    const SongPattern* find(uint32_t id) const { for (const auto& p : patterns_) if (p.id == id) return &p; return nullptr; }
    uint32_t nextId_ = 1;
    std::vector<SongPattern> patterns_;
    std::vector<SongClip> clips_;
};
class SongScheduler {
public:
    explicit SongScheduler(const Song& song) : timeline_(song.events(0, 4096)) {}
    template<class Emit> void process(Block block, Emit emit) {
        window_.process(block, [&](double from, double to) {
            for (const auto& event : timeline_) {
                if (event.time < from * 4 || event.time >= to * 4) continue;
                auto midi = event.midi;
                if (event.on) {
                    if (activeCount_ >= active_.size()) continue;
                    emit(midi); active_[activeCount_++] = midi;
                } else {
                    for (size_t i = 0; i < activeCount_; ++i) {
                        if (active_[i].port != midi.port || active_[i].status != midi.status || active_[i].data1 != midi.data1) continue;
                        midi.status = (midi.status & 15) | 0x80; midi.data2 = 0; emit(midi);
                        active_[i] = active_[--activeCount_];
                        break;
                    }
                }
            }
        }, [&] { release(emit); });
    }
    template<class Emit> void stop(Emit emit) { release(emit); window_.clear(); }
private:
    template<class Emit> void release(Emit emit) {
        for (size_t i = 0; i < activeCount_; ++i) {
            auto midi = active_[i]; midi.status = (midi.status & 15) | 0x80; midi.data2 = 0; emit(midi);
        }
        activeCount_ = 0;
    }
    TransportWindow window_;
    std::vector<SongEvent> timeline_;
    std::array<Message, 256> active_{};
    size_t activeCount_ = 0;
};
}
