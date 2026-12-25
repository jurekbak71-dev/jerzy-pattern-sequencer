#include "mpc_plugin.h"
#include "alsa_output.hpp"
#include "midi_queue.hpp"
#include "studio.hpp"
#include "studio_audio.hpp"
#include "studio_params.hpp"
#include "studio_export.hpp"
#include <chrono>
#include <thread>
#include <mutex>
#include <fstream>
#include <sstream>
#include <filesystem>

namespace {
using namespace jerzy;
class FLstoodio : public mpc::Plugin {
    enum class State {Starting,Ready,Unavailable,Fault};
    enum class FeedbackCode {Idle,Added,Full,WrongRoute,Overlap,Unavailable,Copied,Edited};
    Studio studio_;
    StudioPlayer player_;
    SongClock songClock_; AudioPlayer audio_; SampleBank bank_;
    std::atomic<bool> wavReload_{true}; std::atomic<double> bpm_{120};
    std::mutex mutex_;
    int selected_=0;
    std::atomic<int> subscribersA_{-1},subscribersB_{-1},sent_{0},sendErrors_{0},hostStatus_{0},testRoute_{-1};
    MidiQueue padQueue_;
    std::atomic<bool> refresh_{false},namesRequest_{false};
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
        mpc::PluginInfo i;i.name="Jerzy FLstoodio v0.9.0";i.vendor="Jerzy";i.uniqueId=MPC_FOURCC('J','r','P','9');i.version=900;i.isInstrument=true;i.numInputs=0;i.numOutputs=2;return i;
    }
    void add(const std::string& id,const std::string& name,int min,int max,int def,bool toggle=false){
        mpc::Param p;p.id=id;p.name=name;p.kind=toggle?mpc::Param::Kind::Bool:mpc::Param::Kind::Int;p.min=min;p.max=max;p.def=def;p.automatable=false;addParam(p);
    }
    void raw(int i,int v){values_[i]->store(param(i).toNormalised(v),std::memory_order_relaxed);}
    int grid()const{return GridTicks[std::clamp(getInt(Grid),0,7)];}
    int songGrid()const{return getInt(SongGrid)==0?Bar:GridTicks[getInt(SongGrid)-1];}
    int pianoTime(int col)const{return ((getInt(PianoPage)-1)*8+col)*grid();}
    int pianoPitch(int row)const{return getInt(Octave)*12+11-row;}
    int stepTime(int i)const{return ((getInt(StepPage)-1)*32+i)*grid();}
    int songRoute(int row)const{return getInt(SongPort)==2?32+row:getInt(SongPort)*16+getInt(SongGroup)*8+row;}
    int songTime(int col)const{return ((getInt(SongPage)-1)*8+col)*songGrid();}
    static const std::array<const char*,24>& aliases(){
        static const std::array<const char*,24> a={"A/B channel","Kick","Snare","Hi-hat","Drums","Percussion","Bass","Sub Bass","Piano","Keys","Organ","Synth","Lead","Pad","Strings","Guitar","Acoustic","Brass","Vocal","FX","Sampler","DrumSynth","Hype","TubeSynth"};return a;
    }
    void sync(){
        auto& a=studio_.patterns[selected_];
        raw(StepSelect,selected_+1);raw(PianoSelect,selected_+1);
        for(int p:{StepPort,PianoPort})raw(p,a.port);
        for(int p:{StepChannel,PianoChannel})raw(p,a.channel+1);
        for(int p:{StepVel,PianoVel})raw(p,a.velocity);
        raw(Grid,a.grid);raw(StepLength,(a.length+a.unit()-1)/a.unit());
        raw(StepSwing,a.swing);raw(StepChance,a.chance);raw(StepMute,a.mute);raw(PianoBars,(a.length+a.unit()-1)/a.unit());raw(Source,a.source);raw(SampleFile,std::max(0,findWav(bank_,a.sample)+1));raw(Gain,a.gain);raw(Pan,a.pan);raw(TrimStart,a.trimStart);raw(TrimEnd,a.trimEnd);int f=a.stepAt(stepTime(getInt(FocusStep)-1));raw(FocusVel,f<0?a.velocity:a.notes[f].vel);
        int wav=findWav(bank_,a.sample);for(int j=0;j<32;++j){int peak=0;if(wav>=0){auto& frames=bank_[wav].frames;size_t begin=frames.size()*j/32,end=frames.size()*(j+1)/32;for(size_t k=begin;k<end;k+=std::max<size_t>(1,(end-begin)/256))peak=std::max(peak,int(100*std::max(std::abs(frames[k][0]),std::abs(frames[k][1]))));}raw(WaveBase+j,(peak*15+50)/100);}
        for(int i=0;i<32;++i){int n=a.stepAt(stepTime(i));raw(StepOn+i,n>=0);raw(StepPitch+i,n>=0?a.notes[n].pitch:a.pitch[i]);}
        for(int i=0;i<64;++i){
            int c=studio_.clipAt(songRoute(i/8),songTime(i%8),songGrid());
            raw(SongCell+i,c>=0);songLabels_[i].store(c<0?0:(studio_.clips[c].start>=songTime(i%8)?studio_.clips[c].pattern+1:-(studio_.clips[c].pattern+1)));
        }
        for(int i=0;i<96;++i)raw(PianoCell+i,a.noteAt(pianoTime(i%8),pianoPitch(i/8),grid())>=0);
        for(int i=0;i<8;++i)raw(RouteLabel+i,songRoute(i));
        raw(PatternTarget,a.route()+(a.source?32:0));raw(FocusPitch,getInt(StepPitch+getInt(FocusStep)-1));
        raw(NameAlias,0);for(int k=1;k<int(aliases().size());++k)if(studio_.instruments[getInt(NameRoute)]==aliases()[k])raw(NameAlias,k);
    }
    void selectPattern(int id){if(studio_.valid(id)){selected_=id;raw(StepPage,1);raw(PianoPage,1);raw(SongSelect,id+1);raw(ExportSelect,id+1);}else feedback_=FeedbackCode::Unavailable;}
    void newPattern(bool step){
        int id=studio_.add(step);
        if(id<0){feedback_=FeedbackCode::Full;return;}
        selectPattern(id);feedback_=FeedbackCode::Added;
    }
    void loadNames(){
        const auto dir=moduleExportRoot();
        if(dir.empty()){feedback_=FeedbackCode::Unavailable;return;}
        std::ifstream f(std::filesystem::path(dir).parent_path()/"Jerzy Names.txt");
        if(!f){feedback_=FeedbackCode::Unavailable;return;}
        std::lock_guard<std::mutex> l(mutex_);
        std::string line;int lines=0;
        while(lines++<64&&std::getline(f,line)){
            if(line.size()>128)continue;
            auto eq=line.find('=');if(eq==std::string::npos)continue;
            auto key=line.substr(0,eq),value=line.substr(eq+1,64);
            if(!value.empty()&&value.back()=='\r')value.pop_back();
            if(key=="Song"){studio_.title=value;continue;}
            if(key.size()<2||key.size()>3||(key[0]!='A'&&key[0]!='B'))continue;
            int channel=0;bool digits=true;for(size_t k=1;k<key.size();++k){if(key[k]<'0'||key[k]>'9'){digits=false;break;}channel=channel*10+key[k]-'0';}
            if(digits&&channel>=1&&channel<=16)studio_.instruments[(key[0]=='B'?16:0)+channel-1]=value;
        }
        sync();feedback_=FeedbackCode::Edited;refresh_=true;
    }
    template<class Emit>void clearLive(Emit emit){
        for(size_t i=0;i<live_.size();++i)if(liveOn_[i]){auto m=live_[i];m.status=(m.status&15)|0x80;m.data2=0;emit(m);liveOn_[i]=false;}
    }
public:
    FLstoodio():Plugin(info()){
        auto b=[&](const char* id,const char* name,int d=0){add(id,name,0,1,d,true);};
        auto n=[&](const char* id,const char* name,int lo,int hi,int d){add(id,name,lo,hi,d);};
        b("ready","Ready");b("enable","Enable");n("mode","Play Mode",0,2,0);b("panic","Panic");n("transpose","Transpose",-12,12,0);
        n("step_sel","Step Pattern",1,MaxPatterns,1);b("step_add","Add Step");n("step_port","Step Port",0,1,0);n("step_ch","Step Channel",1,16,1);n("step_length","Steps",1,MaxBars*48,32);n("step_vel","Step Velocity",1,127,90);n("step_swing","Swing",0,50,0);n("step_chance","Chance",0,100,100);b("step_mute","Mute");
        n("piano_sel","Piano Pattern",1,MaxPatterns,1);b("piano_add","Add Piano");n("piano_port","Piano Port",0,1,0);n("piano_ch","Piano Channel",1,16,1);n("piano_bars","Length Bars",1,MaxBars*48,16);n("piano_vel","Piano Velocity",1,127,90);n("grid","Grid",0,7,2);n("duration","Note Length",1,16,1);n("octave","Octave",0,10,5);n("piano_page","Time Page",1,MaxBars*6,1);
        n("song_sel","Place Pattern",1,MaxPatterns,1);n("song_port","Song Port",0,2,0);n("song_group","Channels",0,1,0);n("song_page","Bar Page",1,MaxBars*6,1);
        n("export_bars","Export Bars",0,16,0);b("save","Save Pattern");b("export_status","Export Status");b("live","Live Thru");n("live_port","Live Port",0,1,0);n("live_ch","Live Channel",1,16,1);b("feedback","Edit Status");b("copy","Copy Pattern");n("export_select","Export Pattern",1,MaxPatterns,1);n("position","Play Step",0,32,0);
        for(int i=0;i<32;++i)add("step_on_"+std::to_string(i),"Step "+std::to_string(i+1),0,1,0,true);
        for(int i=0;i<32;++i)add("step_pitch_"+std::to_string(i),"Pitch "+std::to_string(i+1),0,127,60);
        for(int i=0;i<64;++i)add("song_cell_"+std::to_string(i),"Clip "+std::to_string(i+1),0,1,0,true);
        for(int i=0;i<96;++i)add("piano_cell_"+std::to_string(i),"Note "+std::to_string(i+1),0,1,0,true);
        for(int i=0;i<8;++i)add("route_"+std::to_string(i),"Route "+std::to_string(i+1),0,39,i);
        n("step_page","Step Page",1,MaxBars*2,1);b("pads","Pad Edit");b("pad_bank","Pad Bank");n("pad_base","Pad Base",0,112,36);b("test_midi","Test MIDI");n("sub_a","A Receivers",0,64,0);n("sub_b","B Receivers",0,64,0);n("sent","MIDI Sent",0,1000000,0);n("host_status","Host Status",0,4,0);n("target","Instrument",0,63,0);n("title","Song Title",0,1,0);n("name_route","Name Route",0,31,0);n("name_alias","Instrument Name",0,int(aliases().size())-1,0);b("load_names","Load Names");
        b("step_prev","Prev Step Page");b("step_next","Next Step Page");b("piano_prev","Prev Time Page");b("piano_next","Next Time Page");b("song_prev","Prev Song Page");b("song_next","Next Song Page");b("pattern_prev","Prev Pattern");b("pattern_next","Next Pattern");
        for(int i=0;i<32;++i)add("step_led_"+std::to_string(i),"Play LED "+std::to_string(i+1),0,1,0,true);
        for(int i=0;i<8;++i)add("piano_led_"+std::to_string(i),"Piano LED "+std::to_string(i+1),0,1,0,true);
        for(int i=0;i<8;++i)add("song_led_"+std::to_string(i),"Song LED "+std::to_string(i+1),0,1,0,true);
        n("focus_step","Edit Step",1,32,1);n("focus_pitch","Step Note",0,127,60);b("bars_minus","Bars Minus");b("bars_plus","Bars Plus");n("send_errors","Send Errors",0,1000000,0);
        n("song_grid","Song Grid",0,8,0);n("repeats","Clip Repeats",1,128,1);n("source","Source",0,2,0);n("sample_file","WAV File",0,32,0);b("reload_wav","Reload WAV");n("gain","Gain",0,100,100);n("pan","Pan",0,100,50);n("trim_start","Trim Start",0,99,0);n("trim_end","Trim End",1,100,100);b("fit_wav","Fit WAV");n("audio_status","Audio Status",0,32,0);n("focus_vel","Note Velocity",1,127,90);
        for(int p:AdjustTargets){b(("minus_"+std::to_string(p)).c_str(),"Minus");b(("plus_"+std::to_string(p)).c_str(),"Plus");}
        for(int j=0;j<32;++j)add("wave_"+std::to_string(j),"Wave Peak",0,15,0);
        sync();
        worker_=std::thread([this]{outputLoop();});
        exportWorker_=std::thread([this]{
            while(!shutdown_.load()){
                if(wavReload_.exchange(false)){
                    SampleBank files;size_t remaining=8*1024*1024;std::error_code ec;
                    auto root=moduleExportRoot();
                    if(!root.empty()){
                        std::vector<std::filesystem::path> paths;
                        for(std::filesystem::directory_iterator it(std::filesystem::path(root).parent_path()/"Jerzy Samples",ec),end;!ec&&it!=end;it.increment(ec)){
                            auto path=it->path();auto ext=path.extension().string();if((ext==".wav"||ext==".WAV")&&path.filename().string().size()<=64)paths.push_back(path);
                        }
                        std::sort(paths.begin(),paths.end());
                        for(auto& path:paths){if(files.size()>=32||!remaining)break;Wav w;if(loadWav(path,w,remaining)){remaining-=w.frames.size();files.push_back(std::move(w));}}
                    }
                    std::lock_guard<std::mutex> lock(mutex_);audio_.stop();bank_.swap(files);raw(AudioStatus,int(bank_.size()));sync();refresh_=true;
                }
                if(exportState_.load(std::memory_order_acquire)==ExportStatus::Busy){
                    auto data=exportJob_.p.source?std::string{}:studioPatternFile(exportJob_.p,exportJob_.id,exportJob_.bars,exportJob_.transpose);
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
        if(i>=AdjustBase&&i<ParamCount){if(v){raw(i,0);int p=AdjustTargets[(i-AdjustBase)/2];int x=std::clamp(getInt(p)+((i-AdjustBase)%2?1:-1),int(param(p).min),int(param(p).max));raw(p,x);parameterChanged(p,float(x));}return;}
        if(i==AudioStatus||i>=WaveBase)return;
        if(i==SendErrors||i==Ready||i==Enable||i==Mode||i==Panic||i==Transpose||i==ExportStatusParam||i==Feedback||i==PlayPosition||(i>=RouteLabel&&i<StepPage)||(i>=SubA&&i<=SongTitle)||(i>=StepLED&&i<FocusStep))return;
        if(i==Live||i==LivePort||i==LiveChannel||i==ExportBars||i==PadEdit||i==PadBank||i==PadBase)return;
        bool edit=false;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            auto& a=studio_.patterns[selected_];
            if(i==StepSelect||i==PianoSelect){selectPattern(v-1);edit=true;}
            else if(i==StepAdd||i==PianoAdd){if(v){newPattern(i==StepAdd);raw(i,0);edit=true;}}
            else if(i==StepPort||i==PianoPort){a.port=v;edit=true;}
            else if(i==StepChannel||i==PianoChannel){a.channel=v-1;edit=true;}
            else if(i==StepLength){a.resize(v*a.unit());edit=true;}
            else if(i==StepVel||i==PianoVel){a.setVelocity(v);edit=true;}
            else if(i==StepSwing){a.swing=v;edit=true;}
            else if(i==StepChance){a.chance=v;edit=true;}
            else if(i==StepMute){a.mute=v;edit=true;}
            else if(i==PianoBars){a.resize(v*a.unit());edit=true;}
            else if((i==BarsMinus||i==BarsPlus)&&v){raw(i,0);a.resize(std::max(1,(a.length+a.unit()-1)/a.unit()+(i==BarsPlus?1:-1))*a.unit());edit=true;}
            else if(i==Grid){a.grid=v;a.resize(((a.length+a.unit()-1)/a.unit())*a.unit());raw(StepPage,1);raw(PianoPage,1);edit=true;}
            else if(i==Source){a.source=v;edit=true;}
            else if(i==SampleFile){if(v<=int(bank_.size()))a.sample=v?bank_[v-1].name:"";edit=true;}
            else if(i==ReloadWav&&v){raw(i,0);wavReload_=true;}
            else if(i==Gain){a.gain=v;edit=true;}
            else if(i==Pan){a.pan=v;edit=true;}
            else if(i==TrimStart){a.trimStart=std::min(v,a.trimEnd-1);edit=true;}
            else if(i==TrimEnd){a.trimEnd=std::max(v,a.trimStart+1);edit=true;}
            else if(i==FitWav&&v){raw(i,0);int f=findWav(bank_,a.sample);if(f>=0){double ticks=bank_[f].frames.size()/double(bank_[f].rate)*(a.trimEnd-a.trimStart)/100.*bpm_.load()*Ticks/60.;a.resize(std::max(1,int(std::ceil(ticks/a.unit())))*a.unit());edit=true;}}
            else if(i==FocusVel){int k=a.stepAt(stepTime(getInt(FocusStep)-1));if(k>=0){a.notes[k].vel=v;edit=true;}}
            else if(i==FocusPitch){int k=getInt(FocusStep)-1;a.pitch[k]=v;edit=a.stepPitch(stepTime(k),v);}
            else if(i==SongSelect||i==ExportSelect){if(!studio_.valid(v-1)){raw(i,selected_+1);feedback_=FeedbackCode::Unavailable;}}
            else if(i==TestNote&&v){raw(i,0);testRoute_=a.route();}
            else if(i==LoadNames&&v){raw(i,0);namesRequest_=true;}
            else if(i==NameAlias){studio_.instruments[getInt(NameRoute)]=v?aliases()[v]:"";}
            else if(i>=StepPrev&&i<=PatternNext&&v){
                raw(i,0);
                if(i==PatternPrev||i==PatternNext){selectPattern(std::clamp(selected_+(i==PatternNext?1:-1),0,int(studio_.patterns.size())-1));edit=true;}
                else{
                    int target=i<=StepNext?StepPage:i<=PianoNext?PianoPage:SongPage;
                    int delta=(i==StepNext||i==PianoNext||i==SongNext)?1:-1;
                    int hi=target==StepPage?MaxBars*2:MaxBars*6;
                    raw(target,std::clamp(getInt(target)+delta,1,hi));
                }
            }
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
                    StudioPattern p=studio_.patterns[id];int target=studio_.add(false);studio_.patterns[target]=std::move(p);
                    selectPattern(target);feedback_=FeedbackCode::Copied;edit=true;
                }else feedback_=FeedbackCode::Full;}
            }else if(i>=StepOn&&i<StepPitch){int k=i-StepOn;raw(FocusStep,k+1);edit=a.step(stepTime(k),getInt(StepPitch+k),v);}
            else if(i>=StepPitch&&i<SongCell){int k=i-StepPitch;a.pitch[k]=v;edit=a.stepPitch(stepTime(k),v);}
            else if(i>=SongCell&&i<PianoCell){
                int j=i-SongCell,route=songRoute(j/8),t=songTime(j%8),id=getInt(SongSelect)-1;
                if(v){if(!studio_.valid(id))feedback_=FeedbackCode::Unavailable;else if((route>=32)!=(studio_.patterns[id].source!=0))feedback_=FeedbackCode::WrongRoute;else if(!studio_.place(id,route,t,getInt(Repeats)))feedback_=FeedbackCode::Overlap;else {edit=true;feedback_=FeedbackCode::Edited;}}
                else if(studio_.erase(route,t,songGrid())){edit=true;feedback_=FeedbackCode::Edited;}
            }else if(i>=PianoCell&&i<RouteLabel){
                int j=i-PianoCell;if(a.cell(pianoTime(j%8),pianoPitch(j/8),grid(),grid()*getInt(Duration),v)){edit=true;feedback_=FeedbackCode::Edited;}
            }
            if(edit){for(auto& c:studio_.clips){auto& p=studio_.patterns[c.pattern];if(p.length>MaxBars*Bar-c.start)p.resize(MaxBars*Bar-c.start);c.repeats=std::max(1,std::min(c.repeats,(MaxBars*Bar-c.start)/p.length));}}
            sync();
        }
        if(edit)reset_=true;
        requestDisplayUpdate();
    }
    void saveExtraState(std::vector<uint8_t>& out)override{std::lock_guard<std::mutex> lock(mutex_);out=studioState(studio_,selected_);}
    void loadExtraState(const uint8_t* d,size_t n)override{
        {std::lock_guard<std::mutex> lock(mutex_);if(!readStudio(studio_,selected_,d,n))return;sync();}
        reset_=true;requestDisplayUpdate();
    }
    bool formatValue(int i,float,std::string& value)override{
        if(i==Ready){switch(state_.load()){case State::Starting:value="Starting";break;case State::Ready:value="ALSA ready";break;case State::Unavailable:value="No ALSA";break;case State::Fault:value="MIDI fault";break;}return true;}
        if(i==HostStatus){value=std::array<const char*,5>{"No callback","No clock","Stopped","Playing","Clock invalid"}[hostStatus_.load()];return true;}
        if(i==SubA||i==SubB){int c=i==SubA?subscribersA_.load():subscribersB_.load();value=c<0?"Unknown":std::to_string(c);return true;}
        if(i==Sent||i==SendErrors){value=std::to_string(i==Sent?sent_.load():sendErrors_.load());return true;}
        if(i==Mode){value=std::array<const char*,3>{"PATTERN","SONG","PATTERN"}[getInt(i)];return true;}
        if(i==Grid){value=std::array<const char*,8>{"1/4","1/8","1/16","1/32","1/4T","1/8T","1/16T","1/32T"}[getInt(i)];return true;}
        if(i==SongGrid){value=getInt(i)==0?"Bar":std::array<const char*,8>{"1/4","1/8","1/16","1/32","1/4T","1/8T","1/16T","1/32T"}[getInt(i)-1];return true;}
        if(i==SongPort){value=std::array<const char*,3>{"Jerzy A","Jerzy B","Audio"}[getInt(i)];return true;}
        if(i==Source){value=std::array<const char*,3>{"MIDI","Sampler","Linear WAV"}[getInt(i)];return true;}
        if(i==SampleFile){std::lock_guard<std::mutex> lock(mutex_);auto& p=studio_.patterns[selected_];value=p.sample.empty()?"No WAV":p.sample+(findWav(bank_,p.sample)<0?" (missing)":"");return true;}
        if(i==AudioStatus){value=std::to_string(getInt(i))+" WAV loaded";return true;}
        if(i==Octave){value=std::to_string(getInt(i)-1);return true;}
        if(i==StepPort||i==PianoPort||i==SongPort||i==LivePort){value=getInt(i)?"Jerzy B":"Jerzy A";return true;}
        if(i==SongGroup){value=getInt(i)?"9-16":"1-8";return true;}
        if(i==StepSelect||i==PianoSelect||i==SongSelect||i==ExportSelect){value="P"+std::to_string(getInt(i));return true;}
        if(i==PianoPage){value=std::to_string(((getInt(i)-1)*8*grid())/Bar+1)+":"+std::to_string((((getInt(i)-1)*8*grid())%Bar)/grid()+1);return true;}
        if(i==SongPage){value=std::to_string((getInt(i)-1)*8+1)+"-"+std::to_string(getInt(i)*8);return true;}
        if(i==Duration){value=std::to_string(getInt(i))+" cells";return true;}
        if(i==ExportBars&&getInt(i)==0){value="Full";return true;}
        if((i>=StepPitch&&i<SongCell)||i==FocusPitch){int p=getInt(i);value=std::array<const char*,12>{"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"}[p%12]+std::to_string(p/12-1);return true;}
        if(i>=SongCell&&i<PianoCell){int id=songLabels_[i-SongCell].load();value=id>0?"P"+std::to_string(id):id<0?"---":"";return true;}
        if((i>=RouteLabel&&i<StepPage)||i==PatternTarget||i==NameRoute||i==SongTitle){
            std::lock_guard<std::mutex> lock(mutex_);value=i==SongTitle?studio_.title:i==PatternTarget&&getInt(i)>=32?"Internal WAV":studio_.routeName(getInt(i));return true;
        }
        if(i==NameAlias){value=aliases()[getInt(i)];return true;}
        if(i==Feedback){value=std::array<const char*,8>{"Ready","Added","Limit","Wrong route","Overlap","Not found","Copied","Edited"}[int(feedback_.load())];return true;}
        if(i==ExportStatusParam){value=std::array<const char*,7>{"Ready","Saving","Saved","Empty","No path","IO error","STOP first"}[int(exportState_.load())];return true;}
        return false;
    }
    void reset()override{reset_=true;}
    void process(mpc::ProcessContext& ctx)override{
        heartbeat_.fetch_add(1,std::memory_order_relaxed);
        auto emit=[&](Message event){if(state_.load()!=State::Ready)return;if(!queue_.push(event))state_=State::Fault;};
        const auto& t=ctx.transport;playing_=t.valid&&t.playing;if(t.tempoValid&&std::isfinite(t.bpm)&&t.bpm>0)bpm_=t.bpm;
        hostStatus_=!t.valid?1:!t.playing?2:(!t.ppqValid||!t.tempoValid||!std::isfinite(t.ppqPos)||!std::isfinite(t.bpm)||t.bpm<=0)?4:3;
        if(getBool(PadEdit)&&!getBool(Live))for(int i=0;i<ctx.numMidiEvents;++i){
            const auto& e=ctx.midi[i];int k=int(e.data[1])-getInt(PadBase);
            if(e.size>=3&&(e.data[0]&0xf0)==0x90&&e.data[2]&&k>=0&&k<16)
                padQueue_.push({0,0,uint8_t(k+(getBool(PadBank)?16:0)),0});
        }
        bool panic=getBool(Panic),live=getBool(Live),enabled=getBool(Enable)&&!panic;
        int mode=getInt(Mode),trans=getInt(Transpose),lp=getInt(LivePort),lc=getInt(LiveChannel)-1;
        if(panic&&!wasPanic_)panicRequest_=true;
        wasPanic_=panic;
        std::unique_lock<std::mutex> lock(mutex_,std::try_to_lock);
        if(!lock.owns_lock())return;
        int selected=selected_;
        if(reset_.exchange(false)||mode!=wasMode_||selected!=wasSelect_||live!=wasLive_||trans!=wasTranspose_||lp!=wasLivePort_||lc!=wasLiveChannel_){player_.stop(emit);audio_.stop();clearLive(emit);}
        if(mode!=wasMode_)songClock_.clear();
        wasMode_=mode;wasSelect_=selected;wasLive_=live;wasTranspose_=trans;wasLivePort_=lp;wasLiveChannel_=lc;
        if(live){
            for(int i=StepLED;i<FocusStep;++i)raw(i,0);
            player_.stop(emit);audio_.stop();songClock_.clear();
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
            if(mode==1)block=songClock_.unwrap(block);
            player_.process(block,studio_,selected,mode==1,trans,emit);
            if(ctx.outputs&&ctx.numOutputs>=2)audio_.process(block,studio_,selected,mode==1,trans,bank_,ctx.sampleRate,ctx.outputs[0],ctx.outputs[1],ctx.numFrames);
            int tick=block.playing&&std::isfinite(block.position)&&block.position>=0&&block.position<1e6?int(block.position*Ticks):-1;
            int local=tick>=0?tick%studio_.patterns[selected].length:-1;
            int stepIndex=local>=0?local/grid()-(getInt(StepPage)-1)*32:-1;
            int pianoIndex=local>=0?local/grid()-(getInt(PianoPage)-1)*8:-1;
            int songIndex=tick>=0?tick/songGrid()-(getInt(SongPage)-1)*8:-1;
            raw(PlayPosition,stepIndex>=0&&stepIndex<32?stepIndex+1:0);
            for(int i=0;i<32;++i)raw(StepLED+i,mode!=1&&i==stepIndex);
            for(int i=0;i<8;++i){raw(PianoLED+i,mode!=1&&i==pianoIndex);raw(SongLED+i,mode==1&&i==songIndex);}
        }
    }
    void outputLoop() {
        using namespace std::chrono;
        jerzy::AlsaOutput destination;
        if (!destination.ready()) {
            state_.store(State::Unavailable);
        }else state_.store(State::Ready);
        auto lastBlock = steady_clock::now();
        unsigned lastHeartbeat = 0;
        bool sentNotes = false;
        auto lastRefresh=steady_clock::now(),lastQuery=lastRefresh-milliseconds(250);
        auto testEnd=lastRefresh;int testActive=-1;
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
            if(namesRequest_.exchange(false))loadNames();
            Message pad{};while(padQueue_.pop(pad)){
                int p=StepOn+pad.data1;parameterChanged(p,getBool(p)?0:1);
            }
            if(now-lastQuery>=milliseconds(250)){
                subscribersA_=destination.subscribers(0);subscribersB_=destination.subscribers(1);lastQuery=now;raw(SubA,std::max(0,subscribersA_.load()));raw(SubB,std::max(0,subscribersB_.load()));
            }
            if(now-lastRefresh>=milliseconds(80)){
                // Native UI refresh from non-audio worker; host support is device-dependent.
                raw(Sent,std::min(1000000,sent_.load()));raw(SendErrors,std::min(1000000,sendErrors_.load()));raw(HostStatus,hostStatus_.load());raw(Ready,state_.load()==State::Ready);requestDisplayUpdate();
                lastRefresh=now;
            }
            int test=testRoute_.exchange(-1);
            if(testActive>=0&&(now>=testEnd||test>=0||getBool(Panic))){
                destination.send({uint8_t(testActive/16),uint8_t(0x80|(testActive%16)),60,0});testActive=-1;
            }
            if(test>=0&&!getBool(Panic)){
                if(destination.send({uint8_t(test/16),uint8_t(0x90|(test%16)),60,100})){testActive=test;testEnd=now+milliseconds(220);sent_.fetch_add(1);}else sendErrors_.fetch_add(1);
            }
            const bool requested = panicRequest_.exchange(false);
            jerzy::Message event{};
            while (queue_.pop(event)) {
                if (requested || stale || state_.load() == State::Fault) continue;
                if ((event.status & 0xf0) == 0x90) {
                    routes |= uint32_t{1} << (event.port * 16 + (event.status & 15));
                    sentNotes = true;
                }
                if (destination.send(event)) {if((event.status&0xf0)==0x90)sent_.fetch_add(1);}
                else {
                    // One disconnected route must not disable every other route.
                    sendErrors_.fetch_add(1);
                }
            }
            if (requested || (sentNotes && (stale || state_.load() == State::Fault))) panic();
            if(state_.load()==State::Fault&&destination.ready())state_=State::Ready;
            std::this_thread::sleep_for(microseconds(500));
        }
        if(testActive>=0)destination.send({uint8_t(testActive/16),uint8_t(0x80|(testActive%16)),60,0});
        if (sentNotes) panic();
    }

};
}
MPC_PLUGIN_ENTRY(FLstoodio)
