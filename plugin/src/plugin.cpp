#include "mpc_plugin.h"
#include "alsa_output.hpp"
#include "midi_queue.hpp"
#include "studio.hpp"
#include "studio_params.hpp"
#include "studio_export.hpp"
#include <chrono>
#include <thread>
#include <mutex>

namespace {
using namespace jerzy;
class FLstoodio : public mpc::Plugin {
    enum class State {Starting,Ready,Unavailable,Fault};
    enum class FeedbackCode {Idle,Added,Full,WrongRoute,Overlap,Unavailable,Copied,Edited};
    Studio studio_;
    StudioPlayer player_;
    std::mutex mutex_;
    int step_=0,piano_=1;
    std::atomic<int> stepLabel_{1},pianoLabel_{2};
    std::array<std::atomic<int>,64> songLabels_{};
    std::atomic<State> state_{State::Starting};
    std::atomic<FeedbackCode> feedback_{FeedbackCode::Idle};
    std::atomic<bool> reset_{false},panicRequest_{false},shutdown_{false},playing_{false};
    std::atomic<unsigned> heartbeat_{0};
    std::atomic<ExportStatus> exportState_{ExportStatus::Idle};
    struct ExportJob {StudioPattern p;int id=0,bars=0,transpose=0;};
    ExportJob exportJob_;
    std::thread worker_,exportWorker_;
    MidiQueue queue_;
    int wasMode_=-1,wasSelect_=-1,wasTranspose_=0,wasLivePort_=-1,wasLiveChannel_=-1;
    bool wasPanic_=false,wasLive_=false;
    std::array<Message,2048> live_{};
    std::array<bool,2048> liveOn_{};
    static mpc::PluginInfo info(){
        mpc::PluginInfo i;i.name="Jerzy FLstoodio v0.7.0";i.vendor="Jerzy";i.uniqueId=MPC_FOURCC('J','r','P','7');i.version=700;i.isInstrument=true;i.numInputs=0;i.numOutputs=2;return i;
    }
    void add(const std::string& id,const std::string& name,int min,int max,int def,bool toggle=false){
        mpc::Param p;p.id=id;p.name=name;p.kind=toggle?mpc::Param::Kind::Bool:mpc::Param::Kind::Int;p.min=min;p.max=max;p.def=def;p.automatable=false;addParam(p);
    }
    void raw(int i,int v){values_[i]->store(param(i).toNormalised(v),std::memory_order_relaxed);}
    int grid()const{return Ticks/(1<<std::clamp(getInt(Grid),0,3));}
    int pianoTime(int row)const{return ((getInt(PianoPage)-1)*8+row)*grid();}
    int pianoPitch(int col)const{return getInt(Octave)*12+col;}
    int songRoute(int row)const{return getInt(SongPort)*16+getInt(SongGroup)*8+row;}
    int songTime(int col)const{return ((getInt(SongPage)-1)*8+col)*Bar;}
    int ordinal(int id,bool piano)const{int n=0;for(int j=0;j<=id;++j)if(studio_.patterns[j].piano==piano)++n;return n;}
    int selectOrdinal(int n,bool piano)const{for(int j=0;j<int(studio_.patterns.size());++j)if(studio_.patterns[j].piano==piano&&--n==0)return j;return -1;}
    void sync(){
        auto& a=studio_.patterns[step_];auto& b=studio_.patterns[piano_];
        raw(StepSelect,ordinal(step_,false));stepLabel_=step_+1;raw(StepPort,a.port);raw(StepChannel,a.channel+1);raw(StepLength,a.length/Beat16);raw(StepVel,a.velocity);raw(StepSwing,a.swing);raw(StepChance,a.chance);raw(StepMute,a.mute);
        raw(PianoSelect,ordinal(piano_,true));pianoLabel_=piano_+1;raw(PianoPort,b.port);raw(PianoChannel,b.channel+1);raw(PianoBars,b.length/Bar);raw(PianoVel,b.velocity);
        for(int i=0;i<32;++i){raw(StepOn+i,a.active[i]);raw(StepPitch+i,a.pitch[i]);}
        for(int i=0;i<64;++i){
            int c=studio_.clipAt(songRoute(i/8),songTime(i%8));
            raw(SongCell+i,c>=0);songLabels_[i].store(c<0?0:studio_.clips[c].pattern+1);
        }
        for(int i=0;i<96;++i)raw(PianoCell+i,b.noteAt(pianoTime(i/12),pianoPitch(i%12),grid())>=0);
        for(int i=0;i<8;++i)raw(RouteLabel+i,songRoute(i));
    }
    void newPattern(bool piano){
        int id=studio_.add(piano);
        if(id<0){feedback_=FeedbackCode::Full;return;}
        if(piano){piano_=id;raw(PianoPage,1);}else step_=id;
        raw(SongSelect,id+1);raw(ExportSelect,id+1);feedback_=FeedbackCode::Added;
    }
    template<class Emit>void clearLive(Emit emit){
        for(size_t i=0;i<live_.size();++i)if(liveOn_[i]){auto m=live_[i];m.status=(m.status&15)|0x80;m.data2=0;emit(m);liveOn_[i]=false;}
    }
public:
    FLstoodio():Plugin(info()){
        auto b=[&](const char* id,const char* name,int d=0){add(id,name,0,1,d,true);};
        auto n=[&](const char* id,const char* name,int lo,int hi,int d){add(id,name,lo,hi,d);};
        b("ready","Ready");b("enable","Enable");n("mode","Play Mode",0,2,0);b("panic","Panic");n("transpose","Transpose",-12,12,0);
        n("step_sel","Step Pattern",1,MaxPatterns,1);b("step_add","Add Step");n("step_port","Step Port",0,1,0);n("step_ch","Step Channel",1,16,1);n("step_length","Steps",1,32,32);n("step_vel","Step Velocity",1,127,90);n("step_swing","Swing",0,50,0);n("step_chance","Chance",0,100,100);b("step_mute","Mute");
        n("piano_sel","Piano Pattern",1,MaxPatterns,1);b("piano_add","Add Piano");n("piano_port","Piano Port",0,1,0);n("piano_ch","Piano Channel",1,16,1);n("piano_bars","Length Bars",1,MaxBars,1);n("piano_vel","Piano Velocity",1,127,90);n("grid","Grid",0,3,2);n("duration","Note Length",1,16,1);n("octave","Octave",0,10,5);n("piano_page","Time Page",1,MaxBars*4,1);
        n("song_sel","Place Pattern",1,MaxPatterns,1);n("song_port","Song Port",0,1,0);n("song_group","Channels",0,1,0);n("song_page","Bar Page",1,MaxBars/8,1);
        n("export_bars","Export Bars",0,16,0);b("save","Save Pattern");b("export_status","Export Status");b("live","Live Thru");n("live_port","Live Port",0,1,0);n("live_ch","Live Channel",1,16,1);b("feedback","Edit Status");b("copy","Copy Pattern");n("export_select","Export Pattern",1,MaxPatterns,1);n("position","Play Step",0,32,0);
        for(int i=0;i<32;++i)add("step_on_"+std::to_string(i),"Step "+std::to_string(i+1),0,1,0,true);
        for(int i=0;i<32;++i)add("step_pitch_"+std::to_string(i),"Pitch "+std::to_string(i+1),0,127,60);
        for(int i=0;i<64;++i)add("song_cell_"+std::to_string(i),"Clip "+std::to_string(i+1),0,1,0,true);
        for(int i=0;i<96;++i)add("piano_cell_"+std::to_string(i),"Note "+std::to_string(i+1),0,1,0,true);
        for(int i=0;i<8;++i)add("route_"+std::to_string(i),"Route "+std::to_string(i+1),0,31,i);
        sync();
        worker_=std::thread([this]{outputLoop();});
        exportWorker_=std::thread([this]{
            while(!shutdown_.load()){
                if(exportState_.load(std::memory_order_acquire)==ExportStatus::Busy){
                    auto data=studioPatternFile(exportJob_.p,exportJob_.id,exportJob_.bars,exportJob_.transpose);
                    auto result=savePatternData(data,moduleExportRoot(),"Jerzy-P"+std::to_string(exportJob_.id+1)+"-");
                    exportState_.store(result,std::memory_order_release);
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
        });
    }
    ~FLstoodio()override{shutdown_=true;worker_.join();exportWorker_.join();}
    void parameterChanged(int i,float v0)override{
        int v=int(std::lround(v0));
        if(i==Ready||i==Enable||i==Mode||i==Panic||i==Transpose||i==ExportStatusParam||i==Feedback||i==PlayPosition||i>=RouteLabel)return;
        if(i==Live||i==LivePort||i==LiveChannel||i==ExportBars)return;
        bool edit=false;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            auto& a=studio_.patterns[step_];auto& b=studio_.patterns[piano_];
            if(i==StepSelect){int id=selectOrdinal(v,false);if(id>=0){step_=id;edit=true;}else feedback_=FeedbackCode::Unavailable;}
            else if(i==PianoSelect){int id=selectOrdinal(v,true);if(id>=0){piano_=id;edit=true;raw(PianoPage,1);}else feedback_=FeedbackCode::Unavailable;}
            else if(i==StepAdd||i==PianoAdd){if(v){newPattern(i==PianoAdd);raw(i,0);edit=true;}}
            else if(i==StepPort){a.port=v;edit=true;}else if(i==StepChannel){a.channel=v-1;edit=true;}else if(i==StepLength){a.resize(v*Beat16);edit=true;}
            else if(i==StepVel){a.velocity=v;a.rebuild();edit=true;}else if(i==StepSwing){a.swing=v;a.rebuild();edit=true;}else if(i==StepChance){a.chance=v;edit=true;}else if(i==StepMute){a.mute=v;edit=true;}
            else if(i==PianoPort){b.port=v;edit=true;}else if(i==PianoChannel){b.channel=v-1;edit=true;}else if(i==PianoBars){b.resize(v*Bar);edit=true;}else if(i==PianoVel){b.velocity=v;}
            else if(i==SongSelect||i==ExportSelect){if(!studio_.valid(v-1))feedback_=FeedbackCode::Unavailable;}
            else if(i==Save){
                if(v){
                    raw(i,0);
                    if(playing_)exportState_=ExportStatus::StopFirst;
                    else if(exportState_.load()!=ExportStatus::Busy&&studio_.valid(getInt(ExportSelect)-1)){
                        int id=getInt(ExportSelect)-1;exportJob_={studio_.patterns[id],id,getInt(ExportBars),getInt(Transpose)};
                        exportState_.store(ExportStatus::Busy,std::memory_order_release);
                    }
                }
            }else if(i==Copy){
                if(v){raw(i,0);int id=getInt(ExportSelect)-1;if(studio_.valid(id)&&studio_.patterns.size()<MaxPatterns){
                    StudioPattern p=studio_.patterns[id];int target=studio_.add(p.piano);studio_.patterns[target]=std::move(p);
                    raw(ExportSelect,target+1);raw(SongSelect,target+1);if(studio_.patterns[target].piano)piano_=target;else step_=target;feedback_=FeedbackCode::Copied;edit=true;
                }else feedback_=FeedbackCode::Full;}
            }else if(i>=StepOn&&i<StepPitch){a.active[i-StepOn]=v;a.rebuild();edit=true;}
            else if(i>=StepPitch&&i<SongCell){a.pitch[i-StepPitch]=v;a.rebuild();edit=true;}
            else if(i>=SongCell&&i<PianoCell){
                int j=i-SongCell,route=songRoute(j/8),t=songTime(j%8),id=getInt(SongSelect)-1;
                if(v){if(!studio_.valid(id))feedback_=FeedbackCode::Unavailable;else if(studio_.patterns[id].route()!=route)feedback_=FeedbackCode::WrongRoute;else if(!studio_.place(id,route,t))feedback_=FeedbackCode::Overlap;else {edit=true;feedback_=FeedbackCode::Edited;}}
                else if(studio_.erase(route,t)){edit=true;feedback_=FeedbackCode::Edited;}
            }else if(i>=PianoCell&&i<RouteLabel){
                int j=i-PianoCell;if(b.cell(pianoTime(j/12),pianoPitch(j%12),grid(),grid()*getInt(Duration),v)){edit=true;feedback_=FeedbackCode::Edited;}
            }
            sync();
        }
        if(edit)reset_=true;
        requestDisplayUpdate();
    }
    void saveExtraState(std::vector<uint8_t>& out)override{std::lock_guard<std::mutex> lock(mutex_);out=studioState(studio_,step_,piano_);}
    void loadExtraState(const uint8_t* d,size_t n)override{
        {std::lock_guard<std::mutex> lock(mutex_);if(!readStudio(studio_,step_,piano_,d,n))return;sync();}
        reset_=true;requestDisplayUpdate();
    }
    bool formatValue(int i,float,std::string& value)override{
        if(i==Ready){switch(state_.load()){case State::Starting:value="Starting";break;case State::Ready:value="ALSA ready";break;case State::Unavailable:value="No ALSA";break;case State::Fault:value="MIDI fault";break;}return true;}
        if(i==Mode){value=std::array<const char*,3>{"STEP","SONG","PIANO"}[getInt(i)];return true;}
        if(i==Grid){value=std::array<const char*,4>{"1/4","1/8","1/16","1/32"}[getInt(i)];return true;}
        if(i==Octave){value=std::to_string(getInt(i)-1);return true;}
        if(i==StepPort||i==PianoPort||i==SongPort||i==LivePort){value=getInt(i)?"Jerzy B":"Jerzy A";return true;}
        if(i==SongGroup){value=getInt(i)?"9-16":"1-8";return true;}
        if(i==StepSelect||i==PianoSelect||i==SongSelect||i==ExportSelect){value="P"+std::to_string(i==StepSelect?stepLabel_.load():i==PianoSelect?pianoLabel_.load():getInt(i));return true;}
        if(i==PianoPage){value=std::to_string(((getInt(i)-1)*8*grid())/Bar+1)+":"+std::to_string((((getInt(i)-1)*8*grid())%Bar)/grid()+1);return true;}
        if(i==SongPage){value=std::to_string((getInt(i)-1)*8+1)+"-"+std::to_string(getInt(i)*8);return true;}
        if(i==Duration){value=std::to_string(getInt(i))+" cells";return true;}
        if(i==ExportBars&&getInt(i)==0){value="Full";return true;}
        if(i>=StepPitch&&i<SongCell){int p=getInt(i);value=std::array<const char*,12>{"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"}[p%12]+std::to_string(p/12-1);return true;}
        if(i>=SongCell&&i<PianoCell){int id=songLabels_[i-SongCell].load();value=id?"P"+std::to_string(id):"";return true;}
        if(i>=RouteLabel&&i<ParamCount){int r=getInt(i);value=std::string(r/16?"B":"A")+":"+std::to_string(r%16+1);return true;}
        if(i==Feedback){value=std::array<const char*,8>{"Ready","Added","Limit","Wrong route","Overlap","Not found","Copied","Edited"}[int(feedback_.load())];return true;}
        if(i==ExportStatusParam){value=std::array<const char*,7>{"Ready","Saving","Saved","Empty","No path","IO error","STOP first"}[int(exportState_.load())];return true;}
        return false;
    }
    void reset()override{reset_=true;}
    void process(mpc::ProcessContext& ctx)override{
        heartbeat_.fetch_add(1,std::memory_order_relaxed);
        auto emit=[&](Message event){if(!queue_.push(event))state_=State::Fault;};
        const auto& t=ctx.transport;playing_=t.valid&&t.playing;
        bool panic=getBool(Panic),live=getBool(Live),enabled=state_.load()==State::Ready&&getBool(Enable)&&!panic;
        int mode=getInt(Mode),trans=getInt(Transpose),lp=getInt(LivePort),lc=getInt(LiveChannel)-1;
        if(panic&&!wasPanic_)panicRequest_=true;
        wasPanic_=panic;
        std::unique_lock<std::mutex> lock(mutex_,std::try_to_lock);
        if(!lock.owns_lock()){player_.stop(emit);clearLive(emit);return;}
        int selected=mode==2?piano_:step_;
        if(reset_.exchange(false)||mode!=wasMode_||selected!=wasSelect_||live!=wasLive_||trans!=wasTranspose_||lp!=wasLivePort_||lc!=wasLiveChannel_){player_.stop(emit);clearLive(emit);}
        wasMode_=mode;wasSelect_=selected;wasLive_=live;wasTranspose_=trans;wasLivePort_=lp;wasLiveChannel_=lc;
        if(live){
            player_.stop(emit);
            if(!enabled)clearLive(emit);
            else for(int i=0;i<ctx.numMidiEvents;++i){
                auto& e=ctx.midi[i];if(e.size<3)continue;
                int k=e.data[0]&0xf0,p=e.data[1]&127,idx=(e.data[0]&15)*128+p;if(k!=0x90&&k!=0x80)continue;
                if(liveOn_[idx]){auto m=live_[idx];m.status=(m.status&15)|0x80;m.data2=0;emit(m);liveOn_[idx]=false;}
                if(k==0x90&&e.data[2]){live_[idx]={uint8_t(lp),uint8_t(0x90|lc),uint8_t(std::clamp(p+trans,0,127)),e.data[2]};liveOn_[idx]=true;emit(live_[idx]);}
            }
        }else{
            bool loop=t.cycling&&t.cycleEndPpq>t.cycleStartPpq;
            Block block{enabled&&t.valid&&t.playing&&t.ppqValid&&t.tempoValid,t.ppqPos,ctx.numFrames*t.bpm/(60.0*ctx.sampleRate),loop?t.cycleStartPpq:0.,loop?t.cycleEndPpq:0.};
            player_.process(block,studio_,selected,mode==1,trans,emit);
            int pos=block.playing&&std::isfinite(t.ppqPos)&&t.ppqPos>=0?int(std::fmod(t.ppqPos*4,32.0))+1:0;raw(PlayPosition,pos);
        }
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

};
}
MPC_PLUGIN_ENTRY(FLstoodio)
