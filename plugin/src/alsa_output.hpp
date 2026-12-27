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
        ports_.fill(-1);
        library_ = dlopen("libasound.so.2", RTLD_NOW | RTLD_LOCAL);
        if (!library_) return;
        if (!bind(open_, "snd_seq_open") || !bind(close_, "snd_seq_close") ||
            !bind(name_, "snd_seq_set_client_name") ||
            !bind(create_, "snd_seq_create_simple_port") ||
            !bind(output_, "snd_seq_event_output_direct")) return;
        // Query actual subscribers when supported by the device ALSA.
        bind(queryAlloc_,"snd_seq_query_subscribe_malloc");
        bind(queryFree_,"snd_seq_query_subscribe_free");
        bind(queryRoot_,"snd_seq_query_subscribe_set_root");
        bind(queryType_,"snd_seq_query_subscribe_set_type");
        bind(queryIndex_,"snd_seq_query_subscribe_set_index");
        bind(queryCount_,"snd_seq_query_subscribe_get_num_subs");
        bind(query_,"snd_seq_query_port_subscribers");
        bind(clientId_,"snd_seq_client_id");
        if (open_(&sequence_, "default", SND_SEQ_OPEN_OUTPUT, SND_SEQ_NONBLOCK) < 0) {
            sequence_ = nullptr;
            return;
        }
        if (name_(sequence_, "Jerzy MIDI Live") < 0) return;
        for (size_t i = 0; i < ports_.size(); ++i) {
            char name[]="Jerzy A";name[6]=char('A'+i);
            ports_[i] = create_(sequence_, name,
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

    int available()const{return int(std::count_if(ports_.begin(),ports_.end(),[](int p){return p>=0;}));}
    bool ready() const { return available()>0; }

    int subscribers(int port) const {
        if(!ready()||port<0||port>=MidiPorts||ports_[port]<0||!queryAlloc_||!queryFree_||!queryRoot_||!queryType_||!queryIndex_||!queryCount_||!query_||!clientId_)return -1;
        snd_seq_query_subscribe_t* q=nullptr;
        if(queryAlloc_(&q)<0||!q)return -1;
        snd_seq_addr_t root{static_cast<unsigned char>(clientId_(sequence_)),static_cast<unsigned char>(ports_[port])};
        queryRoot_(q,&root);queryType_(q,SND_SEQ_QUERY_SUBS_READ);queryIndex_(q,0);
        int n=query_(sequence_,q)>=0?queryCount_(q):0;
        queryFree_(q);return n;
    }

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
    std::array<int, MidiPorts> ports_{};
    decltype(&snd_seq_open) open_ = nullptr;
    decltype(&snd_seq_close) close_ = nullptr;
    decltype(&snd_seq_set_client_name) name_ = nullptr;
    decltype(&snd_seq_create_simple_port) create_ = nullptr;
    decltype(&snd_seq_event_output_direct) output_ = nullptr;
    decltype(&snd_seq_query_subscribe_malloc) queryAlloc_=nullptr;
    decltype(&snd_seq_query_subscribe_free) queryFree_=nullptr;
    decltype(&snd_seq_query_subscribe_set_root) queryRoot_=nullptr;
    decltype(&snd_seq_query_subscribe_set_type) queryType_=nullptr;
    decltype(&snd_seq_query_subscribe_set_index) queryIndex_=nullptr;
    decltype(&snd_seq_query_subscribe_get_num_subs) queryCount_=nullptr;
    decltype(&snd_seq_query_port_subscribers) query_=nullptr;
    decltype(&snd_seq_client_id) clientId_=nullptr;
};

}
