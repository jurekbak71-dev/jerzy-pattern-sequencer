#include "mpc_plugin.h"
#include "alsa_output.hpp"
#include "midi_queue.hpp"

#include <chrono>
#include <thread>

namespace {

class JerzyMidiLive : public mpc::Plugin {
public:
    JerzyMidiLive() : Plugin(info()) {
        add("reserved", "Ready", mpc::Param::Kind::Bool, 0, 1, 0, false);
        add("enabled", "Enabled", mpc::Param::Kind::Bool, 0, 1, 0);
        add("transpose", "Transpose", mpc::Param::Kind::Int, -12, 12, 0);
        add("velocity", "Velocity", mpc::Param::Kind::Int, 1, 127, 90);
        add("panic", "Panic", mpc::Param::Kind::Bool, 0, 1, 0, false);
        worker_ = std::thread([this] { outputLoop(); });
    }

    ~JerzyMidiLive() override {
        shutdown_.store(true);
        worker_.join();
    }

    bool formatValue(int index, float, std::string& value) override {
        if (index != 0) return false;
        switch (state_.load()) {
        case State::Starting: value = "Starting"; break;
        case State::Ready: value = "ALSA ready"; break;
        case State::Unavailable: value = "No ALSA"; break;
        case State::Fault: value = "MIDI fault"; break;
        }
        return true;
    }

    void reset() override { reset_.store(true); }

    void process(mpc::ProcessContext& ctx) override {
        heartbeat_.fetch_add(1, std::memory_order_relaxed);
        const auto emit = [this](jerzy::Message event) {
            if (!queue_.push(event)) state_.store(State::Fault);
        };
        if (reset_.exchange(false)) scheduler_.stop(emit);
        const bool panic = getBool(4);
        if (panic && !wasPanic_) panicRequest_.store(true);
        wasPanic_ = panic;
        const auto& t = ctx.transport;
        const bool hasLoop = t.cycling && t.cycleEndPpq > t.cycleStartPpq;
        const bool enabled = state_.load() == State::Ready && getBool(1) && !panic;
        scheduler_.process({
            enabled && t.valid && t.playing && t.ppqValid && t.tempoValid,
            t.ppqPos, ctx.numFrames * t.bpm / (60.0 * ctx.sampleRate),
            hasLoop ? t.cycleStartPpq : 0.0, hasLoop ? t.cycleEndPpq : 0.0
        }, getInt(2), getInt(3), emit);
    }

private:
    enum class State { Starting, Ready, Unavailable, Fault };

    static mpc::PluginInfo info() {
        mpc::PluginInfo result;
        result.name = "Jerzy MIDI Live";
        result.vendor = "Jerzy";
        result.uniqueId = MPC_FOURCC('J', 'r', 'P', '1');
        result.version = 100;
        result.isInstrument = true;
        result.numInputs = 0;
        result.numOutputs = 2;
        return result;
    }

    void add(const char* id, const char* name, mpc::Param::Kind kind,
             float min, float max, float def, bool automatable = true) {
        mpc::Param p;
        p.id = id;
        p.name = name;
        p.kind = kind;
        p.min = min;
        p.max = max;
        p.def = def;
        p.automatable = automatable;
        addParam(p);
    }

    void outputLoop() {
        using namespace std::chrono;
        jerzy::AlsaOutput destination;
        if (!destination.ready()) {
            state_.store(State::Unavailable);
            return;
        }
        state_.store(State::Ready);
        auto lastBlock = steady_clock::now();
        unsigned lastHeartbeat = 0;
        bool sentNotes = false;
        const auto panic = [&] {
            for (uint8_t channel = 0; channel < 16; ++channel) {
                const auto port = static_cast<uint8_t>(channel / 8);
                const auto status = static_cast<uint8_t>(0xb0 | channel);
                destination.send({port, status, 64, 0});
                destination.send({port, status, 123, 0});
                destination.send({port, status, 120, 0});
            }
            sentNotes = false;
        };

        while (!shutdown_.load()) {
            const auto heartbeat = heartbeat_.load(std::memory_order_relaxed);
            const auto now = steady_clock::now();
            if (heartbeat != lastHeartbeat) {
                lastHeartbeat = heartbeat;
                lastBlock = now;
            }
            const bool stale = now - lastBlock > milliseconds(150);
            const bool requested = panicRequest_.exchange(false);
            jerzy::Message event{};
            while (queue_.pop(event)) {
                if (requested || stale || state_.load() == State::Fault) continue;
                if (!destination.send(event)) {
                    state_.store(State::Fault);
                    // A failed send can follow a partially delivered broadcast.
                    sentNotes = true;
                } else if ((event.status & 0xf0) == 0x90) {
                    sentNotes = true;
                }
            }
            if (requested || (sentNotes && (stale || state_.load() == State::Fault))) panic();
            std::this_thread::sleep_for(microseconds(500));
        }
        if (sentNotes) panic();
    }

    jerzy::Scheduler scheduler_;
    jerzy::MidiQueue queue_;
    std::atomic<State> state_{State::Starting};
    std::atomic<unsigned> heartbeat_{0};
    std::atomic<bool> reset_{false};
    std::atomic<bool> panicRequest_{false};
    std::atomic<bool> shutdown_{false};
    bool wasPanic_ = false;
    std::thread worker_;
};

}

MPC_PLUGIN_ENTRY(JerzyMidiLive)
