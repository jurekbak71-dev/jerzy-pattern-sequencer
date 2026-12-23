#include "mpc_plugin.h"
#include "alsa_output.hpp"
#include "midi_queue.hpp"
#include "pattern_scheduler.hpp"
#include "song_engine.hpp"
#include "mpc_export.hpp"

#include <chrono>
#include <thread>
#include <mutex>

namespace {

jerzy::Song testSong() {
    jerzy::Song song;
    auto drums = song.createPattern("Drums", 16, 0, 0);
    auto bass = song.createPattern("Bass", 12, 1, 0);
    song.addNote(drums, 0, 1, 36, 110);
    song.addNote(drums, 4, 1, 38, 100);
    song.addNote(drums, 8, 1, 36, 105);
    song.addNote(drums, 12, 1, 38, 100);
    song.addNote(bass, 0, 8, 48, 96);
    song.addNote(bass, 8, 4, 43, 88);
    song.place(drums, 0, 32, 0);
    auto second = song.place(drums, 32, 32, 0);
    song.place(bass, 0, 60, 1);
    auto unique = song.makeUnique(second);
    song.addNote(unique, 2, 1, 42, 75);
    return song;
}

class JerzyMidiLive : public mpc::Plugin {
public:
    JerzyMidiLive() : Plugin(info()), song_(testSong()), songScheduler_(song_) {
        add("reserved", "Ready", mpc::Param::Kind::Bool, 0, 1, 0, false);
        add("enabled", "Enabled", mpc::Param::Kind::Bool, 0, 1, 0);
        add("transpose", "Transpose", mpc::Param::Kind::Int, -12, 12, 0);
        add("velocity", "Velocity", mpc::Param::Kind::Int, 1, 127, 90);
        add("panic", "Panic", mpc::Param::Kind::Bool, 0, 1, 0, false);
        add("pattern_mode", "Patterns", mpc::Param::Kind::Bool, 0, 1, 0, false);
        for (size_t lane = 0; lane < jerzy::Patterns{}.size(); ++lane) {
            const std::string prefix = lane == 0 ? "A " : "B ";
            const std::string id = lane == 0 ? "a_" : "b_";
            const auto param = [&](const std::string& key, const std::string& label, int min, int max, int def) {
                add((id + key).c_str(), (prefix + label).c_str(), mpc::Param::Kind::Int, min, max, def, false);
            };
            param("port", "Port", 0, 1, static_cast<int>(lane));
            param("channel", "Channel", 1, 16, lane == 0 ? 1 : 9);
            param("length", "Length", 1, 8, 8);
            param("velocity", "Velocity", 1, 127, 90);
            for (int step = 0; step < jerzy::Pattern::stepCount; ++step) {
                const auto number = std::to_string(step + 1);
                param("step_" + number, number, -1, 127, step == 0 ? (lane == 0 ? 36 : 48) : -1);
            }
        }
        add("song_mode", "Song", mpc::Param::Kind::Bool, 0, 1, 0, false);
        add("live_thru", "Live Thru", mpc::Param::Kind::Bool, 0, 1, 0, false);
        add("export_lane", "Export Pattern", mpc::Param::Kind::Int, 0, 1, 0, false);
        add("export_bars", "Export Bars", mpc::Param::Kind::Int, 1, 16, 1, false);
        add("export_now", "Save Pattern", mpc::Param::Kind::Bool, 0, 1, 0, false);
        add("export_status", "Export Status", mpc::Param::Kind::Int, 0, 1, 0, false);
        add("rack_mode","Rack Mode",mpc::Param::Kind::Bool,0,1,0,false);
        auto ri=[&](const char* id,const char* name,int min,int max,int def){add(id,name,mpc::Param::Kind::Int,min,max,def,false);};
        ri("bank","Bank",1,16,1); ri("track","Track",1,16,1);
        ri("r_port","R Port",0,1,0); ri("r_channel","R Channel",1,16,1);
        ri("r_length","R Length",1,32,16); ri("r_velocity","R Velocity",1,127,90);
        add("r_mute","R Mute",mpc::Param::Kind::Bool,0,1,0,false);
        add("r_solo","R Solo",mpc::Param::Kind::Bool,0,1,0,false);
        ri("r_chance","R Chance",0,100,100); ri("r_swing","R Swing",0,50,0);
        ri("copy_to","Copy To",1,16,2);
        add("copy_bank","Copy Bank",mpc::Param::Kind::Bool,0,1,0,false);
        for(int i=1;i<=32;++i) {
            auto n=std::to_string(i);
            ri(("r_step_"+n).c_str(),("R "+n).c_str(),-1,127,-1);
        }
        worker_ = std::thread([this] { outputLoop(); });
        exportWorker_ = std::thread([this] {
            while (!shutdown_.load()) {
                if (exportState_.load(std::memory_order_acquire) == jerzy::ExportStatus::Busy) {
                    const auto result = jerzy::savePattern(exportJob_, jerzy::moduleExportRoot());
                    exportState_.store(result, std::memory_order_release);
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
        });
    }

    ~JerzyMidiLive() override {
        shutdown_.store(true);
        worker_.join();
        exportWorker_.join();
    }

    void parameterChanged(int index,float plain) override {
        if(index<37||index>80||index==47||index==48)return;
        bool refresh=false;
        {
            std::lock_guard<std::mutex> lock(rackMutex_);
            int v=int(std::lround(plain));
            if(index==37||index==38) {
                if(index==37) selectedBank_=std::clamp(v-1,0,15);
                else selectedTrack_=std::clamp(v-1,0,15);
                syncEditor();refresh=true;
            } else {
                auto& b=rack_[selectedBank_]; auto& l=b.lanes[selectedTrack_];
                switch(index) {
                    case 39:l.port=std::clamp(v,0,1);break;
                    case 40:l.channel=std::clamp(v-1,0,15);break;
                    case 41:l.length=std::clamp(v,1,32);break;
                    case 42:l.velocity=std::clamp(v,1,127);break;
                    case 43:l.mute=v!=0;break;
                    case 44:l.solo=v!=0;break;
                    case 45:l.chance=std::clamp(v,0,100);break;
                    case 46:b.swing=std::clamp(v,0,50);break;
                    default:if(index>=49)l.steps[index-49]=std::clamp(v,-1,127);break;
                }
            }
        }
        if(refresh)requestDisplayUpdate();
    }
    void saveExtraState(std::vector<uint8_t>& out) override {
        std::lock_guard<std::mutex> lock(rackMutex_);out=jerzy::rackState(rack_);
    }
    void loadExtraState(const uint8_t* d,size_t n) override {
        {
            std::lock_guard<std::mutex> lock(rackMutex_);
            if(!jerzy::readRackState(rack_,d,n))return;
            selectedBank_=std::clamp(getInt(37)-1,0,15);
            selectedTrack_=std::clamp(getInt(38)-1,0,15);
            syncEditor();
        }
        reset_.store(true);
        requestDisplayUpdate();
    }

    bool formatValue(int index, float, std::string& value) override {
        if (index >= firstPattern && index < songModeIndex) {
            const int field = (index - firstPattern) % patternParams;
            if (field == 0) {
                value = getInt(index) == 0 ? "Jerzy A" : "Jerzy B";
                return true;
            }
            if (field >= patternFields) {
                constexpr const char* names[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
                const int pitch = getInt(index);
                value = pitch < 0 ? "Rest" : std::string(names[pitch % 12]) + std::to_string(pitch / 12 - 1);
                return true;
            }
        }
        if(index==39){value=getInt(index)==0?"Jerzy A":"Jerzy B";return true;}
        if(index>=49&&index<=80) {
            const char* names[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
            int pitch=getInt(index);value=pitch<0?"Rest":std::string(names[pitch%12])+std::to_string(pitch/12-1);return true;
        }
        if (index == 32) { value = getBool(36)?"Rack track":(getInt(32) == 0 ? "A" : "B"); return true; }
        if (index == 35) {
            switch(exportState_.load()) {
            case jerzy::ExportStatus::Idle: value="Ready"; break;
            case jerzy::ExportStatus::Busy: value="Saving"; break;
            case jerzy::ExportStatus::Saved: value="Saved"; break;
            case jerzy::ExportStatus::Empty: value="Empty"; break;
            case jerzy::ExportStatus::PathError: value="No path"; break;
            case jerzy::ExportStatus::WriteError: value="IO error"; break;
            case jerzy::ExportStatus::StopFirst: value="STOP first"; break;
            }
            return true;
        }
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
        const bool patternMode = getBool(5);
        const bool songMode = getBool(songModeIndex);
        const bool live = getBool(31);
        const bool rackMode=getBool(36);
        bool bankChanged=false;
        {
            std::unique_lock<std::mutex> lock(rackMutex_,std::try_to_lock);
            if(lock.owns_lock()) {
                if(!getBool(48))copyArmed_=true;
                if(getBool(48)&&copyArmed_) {
                    copyArmed_=false;
                    rack_[std::clamp(getInt(47)-1,0,15)]=rack_[selectedBank_];
                }
                bankChanged=selectedBank_!=activeBank_;
                activeBank_=selectedBank_;activeTrack_=selectedTrack_;
                playback_=rack_[activeBank_];
            }
        }
        if (reset_.exchange(false) || patternMode != wasPatternMode_ || songMode != wasSongMode_ || live != wasLive_ || rackMode != wasRackMode_ || bankChanged) {
            scheduler_.stop(emit);
            patternScheduler_.stop(emit);
            songScheduler_.stop(emit);
            releaseLive(emit);
            rackScheduler_.stop(emit);
        }
        wasPatternMode_ = patternMode;
        wasSongMode_ = songMode;
        wasLive_ = live;
        wasRackMode_=rackMode;
        const bool panic = getBool(4);
        if (panic && !wasPanic_) panicRequest_.store(true);
        wasPanic_ = panic;
        const auto& t = ctx.transport;
        const bool save = getBool(34);
        if (!save) exportArmed_ = true;
        if (save && exportArmed_) {
            exportArmed_ = false;
            if (exportState_.load(std::memory_order_acquire) != jerzy::ExportStatus::Busy) {
                if (!t.valid || t.playing) exportState_.store(jerzy::ExportStatus::StopFirst);
                else {
                    const int lane = std::clamp(getInt(32),0,1);
                    exportJob_ = {readPatterns()[lane],getInt(33),getInt(2),lane};
                    if(rackMode) {
                        exportJob_.rack=true;exportJob_.rackLane=playback_.lanes[activeTrack_];
                        exportJob_.bank=activeBank_;exportJob_.lane=activeTrack_;exportJob_.swing=playback_.swing;
                    }
                    exportState_.store(jerzy::ExportStatus::Busy,std::memory_order_release);
                }
            }
        }
        const bool hasLoop = t.cycling && t.cycleEndPpq > t.cycleStartPpq;
        const bool enabled = state_.load() == State::Ready && getBool(1) && !panic;
        const jerzy::Block block{
            enabled && t.valid && t.playing && t.ppqValid && t.tempoValid,
            t.ppqPos, ctx.numFrames * t.bpm / (60.0 * ctx.sampleRate),
            hasLoop ? t.cycleStartPpq : 0.0, hasLoop ? t.cycleEndPpq : 0.0
        };
        if(rackMode) rackScheduler_.process(block,playback_,activeBank_,getInt(2),emit);
        else if (live) {
            if (!enabled) releaseLive(emit);
            else for (int i=0; i<ctx.numMidiEvents; ++i) {
                const auto& e=ctx.midi[i];
                if (e.size < 3) continue;
                const int kind=e.data[0]&0xf0, ch=e.data[0]&15, pitch=e.data[1]&127;
                if (kind!=0x80 && kind!=0x90) continue;
                auto& voice=liveVoices_[ch*128+pitch];
                if (voice.active) {
                    auto off=voice.note; off.status=(off.status&15)|0x80; off.data2=0; emit(off);
                    voice.active=false;
                }
                if (kind==0x90 && e.data[2]) {
                    const auto p=readPatterns()[0];
                    // Preserve incoming velocity, with the global velocity control as gain (90 = unity).
                    voice.note={p.port,static_cast<uint8_t>(0x90|p.channel),
                        static_cast<uint8_t>(std::clamp(pitch+getInt(2),0,127)),
                        static_cast<uint8_t>(std::clamp((int(e.data[2])*getInt(3)+45)/90,1,127))};
                    voice.active=true; emit(voice.note);
                }
            }
        }
        else if (songMode) songScheduler_.process(block, emit);
        else if (patternMode) patternScheduler_.process(block, readPatterns(), getInt(2), emit);
        else scheduler_.process(block, getInt(2), getInt(3), emit);
    }

private:
    jerzy::RackProject rack_{};
    std::mutex rackMutex_;
    jerzy::RackBank playback_{};
    jerzy::RackScheduler rackScheduler_;
    int selectedBank_=0,selectedTrack_=0,activeBank_=0,activeTrack_=0;
    bool wasRackMode_=false,copyArmed_=false;
    void syncEditor() {
        const auto& b=rack_[selectedBank_];const auto& l=b.lanes[selectedTrack_];
        auto setRaw=[&](int i,int v){values_[i]->store(param(i).toNormalised(v),std::memory_order_relaxed);};
        setRaw(39,l.port);setRaw(40,l.channel+1);setRaw(41,l.length);setRaw(42,l.velocity);
        setRaw(43,l.mute);setRaw(44,l.solo);setRaw(45,l.chance);setRaw(46,b.swing);
        for(int i=0;i<32;++i)setRaw(49+i,l.steps[i]);
    }
    struct LiveVoice { jerzy::Message note{}; bool active=false; };
    std::array<LiveVoice,2048> liveVoices_{};
    bool wasLive_=false;
    template<class Emit> void releaseLive(Emit emit) {
        for(auto& v:liveVoices_) if(v.active) {
            auto off=v.note; off.status=(off.status&15)|0x80; off.data2=0; emit(off); v.active=false;
        }
    }
    static constexpr int firstPattern = 6;
    static constexpr int songModeIndex = 30;
    static constexpr int patternFields = 4;
    static constexpr int patternParams = patternFields + jerzy::Pattern::stepCount;

    jerzy::Patterns readPatterns() const {
        jerzy::Patterns patterns;
        for (size_t lane = 0; lane < patterns.size(); ++lane) {
            auto& pattern = patterns[lane];
            const auto offset = firstPattern + static_cast<int>(lane) * patternParams;
            pattern.port = static_cast<uint8_t>(getInt(offset));
            pattern.channel = static_cast<uint8_t>(getInt(offset + 1) - 1);
            pattern.length = getInt(offset + 2);
            pattern.velocity = static_cast<uint8_t>(getInt(offset + 3));
            for (int step = 0; step < jerzy::Pattern::stepCount; ++step) {
                pattern.steps[step] = getInt(offset + patternFields + step);
            }
        }
        return patterns;
    }

    enum class State { Starting, Ready, Unavailable, Fault };

    static mpc::PluginInfo info() {
        mpc::PluginInfo result;
        result.name = "Jerzy FLstoodio v0.6.0";
        result.vendor = "Jerzy";
        result.uniqueId = MPC_FOURCC('J', 'r', 'P', '6');
        result.version = 600;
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
        constexpr uint32_t demoRoutes = 0xff0000ffu;
        uint32_t routes = demoRoutes;
        const auto panic = [&] {
            for (unsigned route = 0; route < 32; ++route) {
                if (!(routes & (uint32_t{1} << route))) continue;
                const auto port = static_cast<uint8_t>(route / 16);
                const auto status = static_cast<uint8_t>(0xb0 | (route % 16));
                destination.send({port, status, 64, 0});
                destination.send({port, status, 123, 0});
                destination.send({port, status, 120, 0});
            }
            routes = demoRoutes;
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
                if ((event.status & 0xf0) == 0x90) {
                    routes |= uint32_t{1} << (event.port * 16 + (event.status & 15));
                    sentNotes = true;
                }
                if (!destination.send(event)) {
                    state_.store(State::Fault);
                    // A failed send can follow a partially delivered broadcast.
                    sentNotes = true;
                }
            }
            if (requested || (sentNotes && (stale || state_.load() == State::Fault))) panic();
            std::this_thread::sleep_for(microseconds(500));
        }
        if (sentNotes) panic();
    }

    jerzy::Song song_;
    jerzy::SongScheduler songScheduler_;
    jerzy::Scheduler scheduler_;
    jerzy::PatternScheduler patternScheduler_;
    jerzy::MidiQueue queue_;
    std::atomic<State> state_{State::Starting};
    std::atomic<unsigned> heartbeat_{0};
    std::atomic<bool> reset_{false};
    std::atomic<bool> panicRequest_{false};
    std::atomic<bool> shutdown_{false};
    bool wasPatternMode_ = false;
    bool wasSongMode_ = false;
    bool wasPanic_ = false;
    std::thread worker_;
    std::thread exportWorker_;
    jerzy::ExportJob exportJob_;
    std::atomic<jerzy::ExportStatus> exportState_{jerzy::ExportStatus::Idle};
    bool exportArmed_ = false;
};

}

MPC_PLUGIN_ENTRY(JerzyMidiLive)
