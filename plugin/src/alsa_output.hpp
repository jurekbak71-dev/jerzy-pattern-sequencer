#pragma once

#include "scheduler.hpp"

#include <alsa/asoundlib.h>
#include <array>
#include <dlfcn.h>

namespace jerzy {

// The SDK cross toolchain supplies libc. Resolve the device's libasound at
// runtime to use its ALSA userspace and leave the host simulator loadable.
class AlsaOutput {
public:
    AlsaOutput() {
        library_ = dlopen("libasound.so.2", RTLD_NOW | RTLD_LOCAL);
        if (!library_) return;
        if (!bind(open_, "snd_seq_open") || !bind(close_, "snd_seq_close") ||
            !bind(name_, "snd_seq_set_client_name") ||
            !bind(create_, "snd_seq_create_simple_port") ||
            !bind(output_, "snd_seq_event_output_direct")) return;
        if (open_(&sequence_, "default", SND_SEQ_OPEN_OUTPUT, SND_SEQ_NONBLOCK) < 0) {
            sequence_ = nullptr;
            return;
        }
        if (name_(sequence_, "Jerzy MIDI Live") < 0) return;
        for (size_t i = 0; i < ports_.size(); ++i) {
            ports_[i] = create_(sequence_, i == 0 ? "Jerzy A" : "Jerzy B",
                                SND_SEQ_PORT_CAP_READ | SND_SEQ_PORT_CAP_SUBS_READ,
                                SND_SEQ_PORT_TYPE_MIDI_GENERIC | SND_SEQ_PORT_TYPE_APPLICATION);
        }
    }

    ~AlsaOutput() {
        if (sequence_) close_(sequence_);
        if (library_) dlclose(library_);
    }

    AlsaOutput(const AlsaOutput&) = delete;
    AlsaOutput& operator=(const AlsaOutput&) = delete;

    bool ready() const { return ports_[0] >= 0 && ports_[1] >= 0; }

    bool send(Message m) {
        if (m.port >= ports_.size() || ports_[m.port] < 0) return false;
        snd_seq_event_t event{};
        snd_seq_ev_set_source(&event, ports_[m.port]);
        snd_seq_ev_set_subs(&event);
        snd_seq_ev_set_direct(&event);
        const int channel = m.status & 15;
        switch (m.status & 0xf0) {
        case 0x80: snd_seq_ev_set_noteoff(&event, channel, m.data1, m.data2); break;
        case 0x90: snd_seq_ev_set_noteon(&event, channel, m.data1, m.data2); break;
        case 0xa0: snd_seq_ev_set_keypress(&event, channel, m.data1, m.data2); break;
        case 0xb0: snd_seq_ev_set_controller(&event, channel, m.data1, m.data2); break;
        case 0xc0: snd_seq_ev_set_pgmchange(&event, channel, m.data1); break;
        case 0xd0: snd_seq_ev_set_chanpress(&event, channel, m.data1); break;
        case 0xe0: snd_seq_ev_set_pitchbend(&event, channel, (m.data2 << 7) + m.data1 - 8192); break;
        default: return false;
        }
        return output_(sequence_, &event) >= 0;
    }

private:
    template<class Fn>
    bool bind(Fn& target, const char* symbol) {
        target = reinterpret_cast<Fn>(dlsym(library_, symbol));
        return target != nullptr;
    }

    void* library_ = nullptr;
    snd_seq_t* sequence_ = nullptr;
    std::array<int, 2> ports_{-1, -1};
    decltype(&snd_seq_open) open_ = nullptr;
    decltype(&snd_seq_close) close_ = nullptr;
    decltype(&snd_seq_set_client_name) name_ = nullptr;
    decltype(&snd_seq_create_simple_port) create_ = nullptr;
    decltype(&snd_seq_event_output_direct) output_ = nullptr;
};

}
