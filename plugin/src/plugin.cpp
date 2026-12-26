#include "mpc_plugin.h"
#include "alsa_output.hpp"
#include "midi_queue.hpp"
#include "studio.hpp"
#include "studio_audio.hpp"
#include "studio_record.hpp"
#include "studio_params.hpp"
#include "studio_export.hpp"
#include <chrono>
#include <thread>
#include <mutex>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <cctype>

namespace {
using namespace jerzy;
class FLstoodio : public mpc::Plugin {
    enum class State {Starting,Ready,Unavailable,Fault};
    enum class FeedbackCode {Idle,Added,Full,WrongRoute,Overlap,Unavailable,Copied,Edited};
    Studio studio_;
    StudioPlayer player_;
    SongClock songClock_; AudioPlayer audio_; SampleBank bank_; WavPreview preview_;
    SongRecorder recorder_; std::atomic<int> recordRequest_{-1};
    std::atomic<bool> wavReload_{true}; std::atomic<double> bpm_{120};
    std::mutex mutex_;
    int selected_=0,pianoTick_=-1,pianoPitch_=-1,clipSelected_=-1,cursorTick_=0;
    std::string songWav_;
    std::filesystem::path browseRoot_,browseDir_;
    std::vector<std::filesystem::path> browseRoots_,browseEntries_;
    struct BrowseJob{int op=0,entry=0;};BrowseJob browseJob_;
    std::atomic<int> browseRequest_{0},songStatus_{0};
    std::atomic<bool> browseInit_{true};
    int getPianoFocus(const StudioPattern& a)const{if(pianoTick_<0||pianoPitch_<0)return -1;return a.noteAt(pianoTick_,pianoPitch_,1);}
    int trackIndex()const{return std::clamp(songRoute(getInt(TrackFocus)-1),0,Tracks-1);}
    static int fine(int n){return (std::max(1,n)-1)%128+1;}
    static int bankValue(int old,int v){return ((std::max(1,old)-1)/128)*128+v;}
    bool resizeTo(int units){auto& a=studio_.patterns[selected_];int ticks=int(std::clamp<int64_t>(int64_t(units)*a.unit(),a.unit(),MaxBars*Bar));if(!studio_.resizePattern(selected_,ticks)){feedback_=FeedbackCode::Overlap;return false;}return true;}
    int songUnits(int ticks)const{return std::max(1,(ticks+songGrid()-1)/songGrid());}
    void songLengthEdit(int kind,int v,bool absolute=false){
        int* target=kind==0?&studio_.songLength:kind==1?&studio_.loopStart:&studio_.loopEnd;
        int offset=kind==1?1:0;int prev=songUnits(*target)+offset;
        if(kind==1)prev=(*target/songGrid())+1;
        if(kind==2&&!*target)prev=songUnits(studio_.end());
        int units=absolute?v:bankValue(prev,v);int ticks=int(std::clamp<int64_t>(int64_t(units-offset)*songGrid(),kind==0?1:0,MaxBars*Bar));
        *target=ticks;if(kind==0)studio_.manual=true;
    }

    std::atomic<int> subscribersA_{-1},subscribersB_{-1},sent_{0},sendErrors_{0},hostStatus_{0},testRoute_{-1};
    MidiQueue padQueue_;
    std::atomic<bool> refresh_{false},namesRequest_{false};
    std::array<std::string,128> songLabels_{};
    std::atomic<State> state_{State::Starting};
    std::atomic<FeedbackCode> feedback_{FeedbackCode::Idle};
    std::atomic<bool> reset_{false},panicRequest_{false},shutdown_{false},playing_{false};
    std::atomic<unsigned> heartbeat_{0};
    std::atomic<ExportStatus> exportState_{ExportStatus::Idle};
    struct ExportJob {StudioPattern p;int id=0,bars=0,transpose=0;};
    ExportJob exportJob_;
    std::thread worker_,exportWorker_;
    MidiQueue queue_;
    int clockMode_=-1;
    int wasMode_=-1,wasSelect_=-1,wasTranspose_=0,wasLivePort_=-1,wasLiveChannel_=-1;
    bool wasPanic_=false,wasLive_=false;
    std::array<Message,2048> live_{};
    std::array<bool,2048> liveOn_{};
    static mpc::PluginInfo info(){
        mpc::PluginInfo i;i.name="Jerzy FLstoodio v0.12.0";i.vendor="Jerzy";i.uniqueId=MPC_FOURCC('J','r','P','C');i.version=1200;i.isInstrument=false;i.wantsMidi=true;i.numInputs=2;i.numOutputs=2;return i;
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
    int songRoute(int row)const{return getInt(SongPort)*8+row;}
    int songZoom()const{return getInt(SongZoom)==0?Bar:GridTicks[getInt(SongZoom)-1];}
    int songTime(int col)const{return ((getInt(SongPage)-1)*8+col)*songZoom();}
    static int cellParam(int row,int col){return col<8?SongCell+row*8+col:SongHit2+row*8+col-8;}
    bool clipValid()const{return clipSelected_>=0&&clipSelected_<int(studio_.clips.size());}
    bool insert(int route,int tick){
        if(studio_.tracks[route].audio&&!songWav_.empty()){
            int w=findWav(bank_,songWav_);if(w<0)return false;const auto& file=bank_[w];
            int len=int(std::clamp(std::ceil(file.frames.size()*bpm_.load()*Ticks/(60.*file.rate)),1.,double(MaxBars*Bar)));
            return studio_.placeAudio(songWav_,route,tick,len,getInt(Repeats));
        }
        int id=getInt(SongSelect)-1;
        return studio_.compatible(id,route)&&studio_.place(id,route,tick,getInt(Repeats));
    }
    static std::string timeText(int t){return std::to_string(t/Bar+1)+":"+std::to_string(t%Bar/Ticks+1)+":"+std::to_string(t%Ticks);}
    int clipVisual(const StudioClip& c,int time,bool selected)const{
        int z=songZoom(),a=std::clamp((c.start-time)*4/z,0,3),b=std::clamp((studio_.endOf(c)-time)*4/z+(((studio_.endOf(c)-time)*4)%z>0),a+1,4);
        int shape=0;for(int k=0;k<a;++k)shape+=4-k;shape+=b-a-1;
        if(!c.audio())return 1+shape+(selected?10:0);
        int peak=0,w=findWav(bank_,c.sample);
        if(w>=0){const auto& file=bank_[w];double rate=file.rate*60./(bpm_.load()*Ticks);
            int begin=std::max(time,c.start),end=std::min(time+z,studio_.endOf(c));
            for(int t=begin;t<end;t+=std::max(1,(end-begin)/96)){size_t f=size_t(((t-c.start+c.offset)%c.cycle)*rate);if(f<file.frames.size())peak=std::max(peak,int(std::ceil(3*std::max(std::abs(file.frames[f][0]),std::abs(file.frames[f][1])))));}}
        return 21+shape*4+std::clamp(peak,0,3)+(selected?40:0);
    }
    static const std::array<const char*,24>& aliases(){
        static const std::array<const char*,24> a={"A/B channel","Kick","Snare","Hi-hat","Drums","Percussion","Bass","Sub Bass","Piano","Keys","Organ","Synth","Lead","Pad","Strings","Guitar","Acoustic","Brass","Vocal","FX","Sampler","DrumSynth","Hype","TubeSynth"};return a;
    }
    void sync(){
        auto& a=studio_.patterns[selected_];
        raw(StepSelect,selected_+1);raw(PianoSelect,selected_+1);
        for(int p:{StepPort,PianoPort})raw(p,a.port);
        for(int p:{StepChannel,PianoChannel})raw(p,a.channel+1);
        raw(DefaultVel,a.velocity);
        int stepNote=a.stepAt(stepTime(getInt(FocusStep)-1));int pn=getPianoFocus(a);
        raw(StepVel,stepNote<0?a.velocity:a.notes[stepNote].vel);raw(PianoVel,pn<0?a.velocity:a.notes[pn].vel);
        raw(PianoFocusView,pn<0?0:1);
        raw(Grid,a.grid);raw(StepLength,fine((a.length+a.unit()-1)/a.unit()));raw(LengthView,(a.length+a.unit()-1)/a.unit());
        raw(StepSwing,a.swing);raw(StepChance,a.chance);raw(StepMute,a.mute);raw(PianoBars,fine((a.length+a.unit()-1)/a.unit()));raw(Source,a.source);raw(SampleFile,std::max(0,findWav(bank_,a.sample)+1));raw(Gain,a.gain);raw(Pan,a.pan);raw(TrimStart,a.trimStart);raw(TrimEnd,a.trimEnd);int f=a.stepAt(stepTime(getInt(FocusStep)-1));raw(FocusVel,f<0?a.velocity:a.notes[f].vel);
        int wav=findWav(bank_,a.sample);for(int j=0;j<32;++j){int peak=0;if(wav>=0){auto& frames=bank_[wav].frames;size_t begin=frames.size()*j/32,end=frames.size()*(j+1)/32;for(size_t k=begin;k<end;k+=std::max<size_t>(1,(end-begin)/256))peak=std::max(peak,int(100*std::max(std::abs(frames[k][0]),std::abs(frames[k][1]))));}raw(WaveBase+j,(peak*15+50)/100);}
        for(int i=0;i<32;++i){int n=a.stepAt(stepTime(i));raw(StepOn+i,n>=0);raw(StepPitch+i,n>=0?a.notes[n].pitch:a.pitch[i]);raw(StepVelBase+i,n>=0?a.notes[n].vel:0);}
        for(int row=0;row<8;++row)for(int col=0;col<8;++col){
            int i=row*16+col,t=songTime(col),c=studio_.clipAt(songRoute(row),t,songZoom());
            raw(cellParam(row,col),c>=0);raw(SongVisual+i,c<0?0:clipVisual(studio_.clips[c],t,c==clipSelected_));
            songLabels_[i].clear();
            if(c>=0){const auto& clip=studio_.clips[c];if(clip.start>=t){
                songLabels_[i]=clip.audio()?std::filesystem::path(clip.sample).stem().string().substr(0,7):"P"+std::to_string(clip.pattern+1);
            }}
        }
        for(int i=0;i<96;++i)raw(PianoCell+i,a.noteAt(pianoTime(i%8),pianoPitch(i/8),grid())>=0);
        for(int i=0;i<8;++i){raw(RouteLabel+i,songRoute(i));raw(TrackSelectBase+i,i==getInt(TrackFocus)-1);}
        const auto& tr=studio_.tracks[trackIndex()];raw(TrackAudio,tr.audio);raw(TrackMidi,tr.midi);raw(TrackMute,tr.mute);raw(TrackSolo,tr.solo);raw(TrackAlias,0);for(int k=1;k<int(aliases().size());++k)if(tr.name==aliases()[k])raw(TrackAlias,k);
        raw(SongManual,studio_.manual);raw(SongLoop,studio_.loop);
        raw(SongLengthFine,fine(songUnits(studio_.songLength)));raw(SongLengthRead,songUnits(studio_.end()));
        raw(LoopStartFine,fine(studio_.loopStart/songGrid()+1));raw(LoopEndFine,fine(songUnits(studio_.loopEnd?studio_.loopEnd:studio_.end())));
        raw(LoopStartRead,studio_.loopStart/songGrid());raw(LoopEndRead,songUnits(studio_.loopLast()));
        raw(BrowserStatus,int(std::min<size_t>(browseEntries_.size(),2048)));
        int maxpage=std::max(1,int((browseEntries_.size()+7)/8));raw(BrowserPage,std::min(getInt(BrowserPage),maxpage));
        for(int j=0;j<8;++j)raw(BrowserPickBase+j,j==getInt(BrowserEntry)-1);
        raw(PatternTarget,a.route()+(a.source?32:0));raw(FocusPitch,getInt(StepPitch+getInt(FocusStep)-1));
        raw(NameAlias,0);for(int k=1;k<int(aliases().size());++k)if(studio_.instruments[getInt(NameRoute)]==aliases()[k])raw(NameAlias,k);
    }
    void selectPattern(int id){if(studio_.valid(id)){selected_=id;pianoTick_=pianoPitch_=-1;raw(StepPage,1);raw(PianoPage,1);raw(SongSelect,id+1);raw(ExportSelect,id+1);}else feedback_=FeedbackCode::Unavailable;}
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
            if(key.size()>1&&key[0]=='T'){int n=0;bool valid=true;for(size_t k=1;k<key.size();++k){if(key[k]<'0'||key[k]>'9'||n>Tracks){valid=false;break;}n=n*10+key[k]-'0';}if(valid&&n>=1&&n<=Tracks)studio_.tracks[n-1].name=value;continue;}
            if(key.size()<2||key.size()>3||(key[0]!='A'&&key[0]!='B'))continue;
            int channel=0;bool digits=true;for(size_t k=1;k<key.size();++k){if(key[k]<'0'||key[k]>'9'){digits=false;break;}channel=channel*10+key[k]-'0';}
            if(digits&&channel>=1&&channel<=16)studio_.instruments[(key[0]=='B'?16:0)+channel-1]=value;
        }
        sync();feedback_=FeedbackCode::Edited;refresh_=true;
    }
    void browse(int op){
        std::error_code ec;
        std::filesystem::path dir,root,path;int entry=-1,pattern=0;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if(browseRoots_.empty()){
                auto base=moduleExportRoot();if(!base.empty())browseRoots_.push_back(std::filesystem::path(base).parent_path());
                for(const char* mount:{"/media","/mnt","/run/media","/home","/data"}){std::error_code e;for(std::filesystem::directory_iterator it(mount,e),end;!e&&it!=end;it.increment(e)){std::error_code t;if(it->is_directory(t)&&!t&&!it->is_symlink(t)){auto p=it->path();if(std::find(browseRoots_.begin(),browseRoots_.end(),p)==browseRoots_.end())browseRoots_.push_back(p);}}}
                if(std::find(browseRoots_.begin(),browseRoots_.end(),std::filesystem::path("/"))==browseRoots_.end())browseRoots_.push_back("/");
                if(browseRoots_.empty())return;
                browseRoot_=browseDir_=browseRoots_.front();
            }
            dir=browseDir_;root=browseRoot_;entry=browseJob_.entry;pattern=selected_;
            if(entry>=0&&entry<int(browseEntries_.size()))path=browseEntries_[entry];
            if(op==BrowserSystem){root=dir="/";}
            if(op==BrowserRoot){auto it=std::find(browseRoots_.begin(),browseRoots_.end(),root);if(it!=browseRoots_.end())++it;root=it==browseRoots_.end()?browseRoots_.front():*it;dir=root;}
        }
        if(op==BrowserLoad||op==BrowserPreview||op==BrowserUse){
            if(path.empty()||!std::filesystem::is_regular_file(path,ec)||path.string().size()>512){feedback_=FeedbackCode::Unavailable;return;}
            std::string key=path.string();int index=-1;{std::lock_guard<std::mutex> lock(mutex_);index=findWav(bank_,key);}
            Wav w;if(index<0&&!loadWav(path,w,8*1024*1024)){feedback_=FeedbackCode::Unavailable;return;}w.name=key;
            std::lock_guard<std::mutex> lock(mutex_);
            index=findWav(bank_,key);if(index<0){size_t total=0;for(auto& f:bank_)total+=f.frames.size();if(bank_.size()>=32||total+w.frames.size()>8*1024*1024){feedback_=FeedbackCode::Full;return;}index=int(bank_.size());bank_.push_back(std::move(w));raw(AudioStatus,int(bank_.size()));}
            if(op==BrowserPreview)preview_.start(index);else if(op==BrowserUse){songWav_=key;raw(ClipTool,1);}else if(studio_.valid(pattern)){auto& p=studio_.patterns[pattern];if(!p.source){bool used=false;for(const auto& c:studio_.clips)if(c.pattern==pattern)used=true;if(used){feedback_=FeedbackCode::WrongRoute;return;}p.source=1;}p.sample=key;reset_=true;}
            feedback_=FeedbackCode::Edited;sync();refresh_=true;return;
        }
        if(op==BrowserUp&&dir!="/"){dir=dir.parent_path();if(dir.empty())dir="/";root="/";}
        if(op==BrowserOpen&&!path.empty()&&std::filesystem::is_directory(path,ec))dir=path;
        std::vector<std::filesystem::path> entries;
        for(std::filesystem::directory_iterator it(dir,ec),end;!ec&&it!=end&&entries.size()<2048;it.increment(ec)){
            std::error_code e;auto p=it->path();if(e)continue;if(it->is_directory(e)){auto canonical=std::filesystem::weakly_canonical(p,e).string();if(!e&&canonical!="/proc"&&canonical!="/sys"&&canonical!="/dev"&&canonical.rfind("/proc/",0)!=0&&canonical.rfind("/sys/",0)!=0&&canonical.rfind("/dev/",0)!=0)entries.push_back(p);continue;}auto ext=p.extension().string();std::transform(ext.begin(),ext.end(),ext.begin(),[](unsigned char ch){return char(std::tolower(ch));});if(ext==".wav"&&it->is_regular_file(e))entries.push_back(p);
        }
        std::sort(entries.begin(),entries.end());std::lock_guard<std::mutex> lock(mutex_);browseRoot_=root;browseDir_=dir;browseEntries_.swap(entries);raw(BrowserPage,1);raw(BrowserEntry,1);sync();refresh_=true;
    }
    template<class Emit>void clearLive(Emit emit){
        for(size_t i=0;i<live_.size();++i)if(liveOn_[i]){auto m=live_[i];m.status=(m.status&15)|0x80;m.data2=0;emit(m);liveOn_[i]=false;}
    }
public:
    FLstoodio():Plugin(info()){
        auto b=[&](const char* id,const char* name,int d=0){add(id,name,0,1,d,true);};
        auto n=[&](const char* id,const char* name,int lo,int hi,int d){add(id,name,lo,hi,d);};
        b("ready","Ready");b("enable","Enable");n("mode","Play Mode",0,2,0);b("panic","Panic");n("transpose","Transpose",-12,12,0);
        n("step_sel","Step Pattern",1,MaxPatterns,1);b("step_add","Add Step");n("step_port","Step Port",0,1,0);n("step_ch","Step Channel",1,16,1);n("step_length","Steps",1,128,32);n("step_vel","Step Velocity",1,127,90);n("step_swing","Swing",0,50,0);n("step_chance","Chance",0,100,100);b("step_mute","Mute");
        n("piano_sel","Piano Pattern",1,MaxPatterns,1);b("piano_add","Add Piano");n("piano_port","Piano Port",0,1,0);n("piano_ch","Piano Channel",1,16,1);n("piano_bars","Length Bars",1,128,16);n("piano_vel","Piano Velocity",1,127,90);n("grid","Grid",0,7,2);n("duration","Note Length",1,16,1);n("octave","Octave",0,10,5);n("piano_page","Time Page",1,MaxBars*6,1);
        n("song_sel","Place Pattern",1,MaxPatterns,1);n("song_port","Song Port",0,4,0);n("song_group","Channels",0,1,0);n("song_page","Bar Page",1,MaxBars*6,1);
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
        n("song_grid","Song Snap",0,8,3);n("repeats","Clip Repeats",1,128,1);n("source","Source",0,2,0);n("sample_file","WAV File",0,32,0);b("reload_wav","Reload WAV");n("gain","Gain",0,100,100);n("pan","Pan",0,100,50);n("trim_start","Trim Start",0,99,0);n("trim_end","Trim End",1,100,100);b("fit_wav","Fit WAV");n("audio_status","Audio Status",0,32,0);n("focus_vel","Note Velocity",1,127,90);
        for(int p:AdjustTargets){b(("minus_"+std::to_string(p)).c_str(),"Minus");b(("plus_"+std::to_string(p)).c_str(),"Plus");}
        for(int j=0;j<32;++j)add("wave_"+std::to_string(j),"Wave Peak",0,15,0);
        n("default_vel","New Note Vel",1,127,90);b("length_bank_down","Length -128");b("length_bank_up","Length +128");n("length_view","Pattern Steps",1,MaxBars*48,32);b("piano_edit","Select Note");b("piano_focus","Selected Note");
        b("song_manual","Manual Length");n("song_len_fine","Song Length",1,128,64);n("song_len_read","Song Steps",1,MaxBars*48,1);b("song_len_down","Song -128");b("song_len_up","Song +128");b("song_loop","Loop Song");n("loop_start_fine","Loop Start",1,128,1);n("loop_end_fine","Loop End",1,128,16);n("loop_start_read","Loop From",0,MaxBars*48,0);n("loop_end_read","Loop To",1,MaxBars*48,1);b("loop_start_down","From -128");b("loop_start_up","From +128");b("loop_end_down","To -128");b("loop_end_up","To +128");n("song_status","Song Status",0,2,0);
        n("track_focus","Edit Track",1,8,1);b("track_audio","Audio Track");n("track_midi","Track MIDI",0,31,0);b("track_mute","Track Mute");b("track_solo","Track Solo");n("track_alias","Track Name",0,int(aliases().size())-1,0);b("append_clip","Append Clip");
        n("browser_entry","Browser Entry",1,8,1);b("browser_open","Open Folder");b("browser_up","Parent Folder");b("browser_load","Load WAV");b("browser_preview","Preview WAV");b("browser_dir","Folder");n("browser_status","Browser Items",0,2048,0);n("browser_page","Browser Page",1,256,1);b("browser_prev","Prev Files");b("browser_next","Next Files");b("browser_root","Next Drive");
        for(int j=0;j<8;++j)add("track_select_"+std::to_string(j),"Track Select",0,1,0,true);
        for(int j=0;j<32;++j)add("step_vel_"+std::to_string(j),"Step Vel",0,127,0);
        for(int p:ExtraAdjustTargets){b(("extra_minus_"+std::to_string(p)).c_str(),"Minus");b(("extra_plus_"+std::to_string(p)).c_str(),"Plus");}
        n("song_zoom","Timeline zoom",0,8,2);n("clip_tool","Clip tool",0,1,1);b("browser_use","Use WAV in Song");b("delete_clip","Delete clip");b("duplicate_clip","Duplicate clip");b("move_back","Move left");b("move_forward","Move right");b("trim_left","Trim start");b("trim_right","Trim end");b("extend_right","Extend / loop");b("split_clip","Split at cursor");b("clip_info","Selected clip");b("song_wav","Chosen Song WAV");b("cursor_info","Cursor");b("zoom_minus","Zoom out");b("zoom_plus","Zoom in");
        for(int j=0;j<64;++j)add("song_hit2_"+std::to_string(j),"Timeline touch",0,1,0,true);
        for(int j=0;j<128;++j)add("song_visual_"+std::to_string(j),"Clip shape",0,100,0);
        for(int j=0;j<8;++j)add("song_led2_"+std::to_string(j),"Play position",0,1,0,true);
        b("rec_arm","Record Song");b("rec_stop","Stop recording");b("input_monitor","Input Monitor",1);n("input_peak","Input Peak",0,100,0);n("rec_state","Record State",0,9,0);b("browser_system","System Root");
        for(int j=0;j<8;++j)add("browser_file_"+std::to_string(j),"File name",0,1,0,true);
        for(int j=0;j<8;++j)add("browser_pick_"+std::to_string(j),"Select file",0,1,0,true);
        b("pattern_sample_name","Pattern source");
        sync();
        worker_=std::thread([this]{outputLoop();});
        exportWorker_=std::thread([this]{
            while(!shutdown_.load()){
                int recordRow=recordRequest_.exchange(-1);
                if(recordRow>=0){
                    size_t available=0;{std::lock_guard<std::mutex> l(mutex_);size_t used=0;for(auto& f:bank_)used+=f.frames.size();if(bank_.size()<32&&used<8*1024*1024)available=8*1024*1024-used;}
                    recorder_.arm(recordRow,available);refresh_=true;
                }
                Wav take;int track=0,at=0,len=0;
                if(recorder_.take(take,track,at,len)){
                    auto dir=moduleExportRoot();std::string path=dir.empty()?"":saveRecording((std::filesystem::path(dir).parent_path()/"Jerzy Recordings").string(),take);
                    if(path.empty())recorder_.state=SongRecorder::Failed;
                    else{
                        take.name=path;
                        std::lock_guard<std::mutex> l(mutex_);
                        size_t used=0;for(auto& f:bank_)used+=f.frames.size();
                        bool inserted=false;
                        if(bank_.size()<32&&used+take.frames.size()<=8*1024*1024&&studio_.placeAudio(path,track,at,len)){
                            bank_.push_back(std::move(take));clipSelected_=int(studio_.clips.size())-1;raw(AudioStatus,int(bank_.size()));inserted=true;reset_=true;
                        }
                        recorder_.state=inserted?SongRecorder::Saved:SongRecorder::SavedOnly;sync();
                    }
                    refresh_=true;
                }
                if(browseInit_.exchange(false))browse(0);
                int job=browseRequest_.exchange(0);if(job)browse(job);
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
                    std::vector<std::string> references;{std::lock_guard<std::mutex> lock(mutex_);for(auto& p:studio_.patterns)if(!p.sample.empty()&&p.sample[0]=='/'&&std::find(references.begin(),references.end(),p.sample)==references.end())references.push_back(p.sample);for(const auto& c:studio_.clips)if(c.audio()&&!c.sample.empty()&&c.sample[0]=='/'&&std::find(references.begin(),references.end(),c.sample)==references.end())references.push_back(c.sample);if(!songWav_.empty()&&std::find(references.begin(),references.end(),songWav_)==references.end())references.push_back(songWav_);}
                    for(auto& path:references){if(files.size()>=32||!remaining)break;Wav w;if(loadWav(path,w,remaining)){w.name=path;remaining-=w.frames.size();files.push_back(std::move(w));}}
                    std::lock_guard<std::mutex> lock(mutex_);audio_.stop();preview_.stop();bank_.swap(files);raw(AudioStatus,int(bank_.size()));sync();refresh_=true;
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
        if((i>=AdjustBase&&i<WaveBase)||(i>=ExtraAdjustBase&&i<SongZoom)){if(v){raw(i,0);bool extra=i>=ExtraAdjustBase;int at=i-(extra?ExtraAdjustBase:AdjustBase);int p=extra?ExtraAdjustTargets[at/2]:AdjustTargets[at/2];if(p==StepLength||p==PianoBars){std::lock_guard<std::mutex> lock(mutex_);auto& a=studio_.patterns[selected_];if(resizeTo(std::max(1,(a.length+a.unit()-1)/a.unit()+(at%2?1:-1))))reset_=true;sync();refresh_=true;return;}int x=std::clamp(getInt(p)+(at%2?1:-1),int(param(p).min),int(param(p).max));raw(p,x);parameterChanged(p,float(x));}return;}
        if(i==InputPeak||i==RecState||i==PatternSampleName||(i>=BrowserFileBase&&i<BrowserPickBase))return;
        if(i==InputMonitor)return;
        if(i==RecStop&&v){raw(i,0);recordRequest_=-1;recorder_.requestStop();return;}
        if((i>=SongVisual&&i<RecArm)||i==ClipInfo||i==SongWav||i==CursorInfo)return;
        if(i==AudioStatus||(i>=WaveBase&&i<DefaultVel)||(i>=StepVelBase&&i<ExtraAdjustBase)||i==LengthView||i==PianoFocusView||i==SongLengthRead||i==LoopStartRead||i==LoopEndRead||i==SongStatus||i==BrowserDir||i==BrowserStatus)return;
        if(i==SendErrors||i==Ready||i==Enable||i==Mode||i==Panic||i==Transpose||i==ExportStatusParam||i==Feedback||i==PlayPosition||(i>=RouteLabel&&i<StepPage)||(i>=SubA&&i<=SongTitle)||(i>=StepLED&&i<FocusStep))return;
        if(i==Live||i==LivePort||i==LiveChannel||i==ExportBars||i==PadEdit||i==PadBank||i==PadBase)return;
        bool edit=false;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            auto& a=studio_.patterns[selected_];
            if(i==RecArm&&v){
                raw(i,0);int st=recorder_.state.load();
                if(st==SongRecorder::Armed||st==SongRecorder::Recording){recorder_.requestStop();}
                else if(st!=SongRecorder::Preparing&&st!=SongRecorder::Ready&&st!=SongRecorder::Saving){
                    if(!studio_.tracks[trackIndex()].audio){feedback_=FeedbackCode::WrongRoute;}
                    else{raw(Enable,1);raw(Mode,1);raw(Live,0);studio_.loop=false;recordRequest_=trackIndex();}
                }
            }
            else if(i>=BrowserPickBase&&i<PatternSampleName&&v){raw(i,0);raw(BrowserEntry,i-BrowserPickBase+1);}
            else if(i==StepSelect||i==PianoSelect){selectPattern(v-1);edit=true;}
            else if(i==StepAdd||i==PianoAdd){if(v){newPattern(i==StepAdd);raw(i,0);edit=true;}}
            else if(i==StepPort||i==PianoPort){a.port=v;edit=true;}
            else if(i==StepChannel||i==PianoChannel){a.channel=v-1;edit=true;}
            else if(i==StepLength||i==PianoBars){edit=resizeTo(bankValue((a.length+a.unit()-1)/a.unit(),v));}
            else if(i==DefaultVel){a.setVelocity(v);}
            else if(i==StepVel||i==FocusVel){edit=a.noteVelocity(a.stepAt(stepTime(getInt(FocusStep)-1)),v);}
            else if(i==PianoVel){edit=a.noteVelocity(getPianoFocus(a),v);}
            else if((i==LengthBankDown||i==LengthBankUp)&&v){raw(i,0);edit=resizeTo(std::max(1,(a.length+a.unit()-1)/a.unit()+(i==LengthBankUp?128:-128)));}
            else if(i==PianoEdit){}
            else if(i==SongManual){studio_.manual=v;edit=true;}
            else if(i==SongLoop){studio_.loop=v;edit=true;}
            else if(i==SongLengthFine||i==LoopStartFine||i==LoopEndFine){songLengthEdit(i==SongLengthFine?0:i==LoopStartFine?1:2,v);edit=true;}
            else if((i==SongLenDown||i==SongLenUp||i==LoopStartDown||i==LoopStartUp||i==LoopEndDown||i==LoopEndUp)&&v){raw(i,0);int kind=i==SongLenDown||i==SongLenUp?0:i==LoopStartDown||i==LoopStartUp?1:2;int units=kind==0?songUnits(studio_.songLength):kind==1?studio_.loopStart/songGrid()+1:songUnits(studio_.loopEnd?studio_.loopEnd:studio_.end());songLengthEdit(kind,std::max(1,units+((i==SongLenUp||i==LoopStartUp||i==LoopEndUp)?128:-128)),true);edit=true;}
            else if(i>=TrackSelectBase&&i<StepVelBase){if(v){raw(TrackFocus,i-TrackSelectBase+1);}}
            else if(i==TrackAudio){auto& tr=studio_.tracks[trackIndex()];bool occupied=false;for(const auto& c:studio_.clips)if(c.route==trackIndex()&&(c.audio()||bool(studio_.patterns[c.pattern].source))!=bool(v))occupied=true;if(!occupied){tr.audio=v;edit=true;}else feedback_=FeedbackCode::WrongRoute;}
            else if(i==TrackMidi){studio_.tracks[trackIndex()].midi=v;edit=true;}
            else if(i==TrackMute){studio_.tracks[trackIndex()].mute=v;edit=true;}
            else if(i==TrackSolo){studio_.tracks[trackIndex()].solo=v;edit=true;}
            else if(i==TrackAlias){studio_.tracks[trackIndex()].name=v?aliases()[v]:"";}
            else if(i==AppendClip&&v){raw(i,0);if(insert(trackIndex(),studio_.trackEnd(trackIndex()))){clipSelected_=int(studio_.clips.size())-1;edit=true;feedback_=FeedbackCode::Edited;}else feedback_=FeedbackCode::Overlap;}
            else if(i==BrowserOpen||i==BrowserUp||i==BrowserLoad||i==BrowserPreview||i==BrowserUse||i==BrowserRoot||i==BrowserSystem){if(v){raw(i,0);browseJob_={i,(getInt(BrowserPage)-1)*8+getInt(BrowserEntry)-1};browseRequest_=i;}}
            else if((i==ZoomMinus||i==ZoomPlus)&&v){raw(i,0);static constexpr int order[]={0,1,5,2,6,3,7,4,8};int idx=0;while(idx<8&&order[idx]!=getInt(SongZoom))++idx;raw(SongZoom,order[std::clamp(idx+(i==ZoomPlus?1:-1),0,8)]);raw(SongPage,std::clamp(cursorTick_/(8*songZoom())+1,1,MaxBars*6));}
            else if(i>=DeleteClip&&i<=SplitClip&&v){
                raw(i,0);if(clipValid()){
                    int k=clipSelected_,step=songGrid();const auto c=studio_.clips[k];
                    if(i==DeleteClip){studio_.clips.erase(studio_.clips.begin()+k);clipSelected_=-1;edit=true;}
                    else if(i==DuplicateClip){edit=studio_.duplicateClip(k);if(edit)clipSelected_=int(studio_.clips.size())-1;}
                    else if(i==MoveBack||i==MoveForward)edit=studio_.moveClip(k,c.start+(i==MoveForward?step:-step));
                    else if(i==TrimLeft)edit=studio_.trimClip(k,step,0);
                    else if(i==TrimRight||i==ExtendRight)edit=studio_.trimClip(k,0,i==ExtendRight?step:-step);
                    else if(i==SplitClip){edit=studio_.splitClip(k,cursorTick_);if(edit)clipSelected_=int(studio_.clips.size())-1;}
                    feedback_=edit?FeedbackCode::Edited:FeedbackCode::Overlap;
                }else feedback_=FeedbackCode::Unavailable;
            }
            else if((i==BrowserPrev||i==BrowserNext)&&v){raw(i,0);raw(BrowserPage,std::clamp(getInt(BrowserPage)+(i==BrowserNext?1:-1),1,std::max(1,int((browseEntries_.size()+7)/8))));raw(BrowserEntry,1);}

            else if(i==StepSwing){a.swing=v;edit=true;}
            else if(i==StepChance){a.chance=v;edit=true;}
            else if(i==StepMute){a.mute=v;edit=true;}
            
            else if((i==BarsMinus||i==BarsPlus)&&v){raw(i,0);edit=resizeTo(std::max(1,(a.length+a.unit()-1)/a.unit()+(i==BarsPlus?1:-1)));}
            else if(i==Grid){int old=a.grid;a.grid=v;int len=((a.length+a.unit()-1)/a.unit())*a.unit();if(studio_.resizePattern(selected_,len)){raw(StepPage,1);raw(PianoPage,1);edit=true;}else{a.grid=old;feedback_=FeedbackCode::Overlap;}}
            else if(i==Source){bool ok=true;for(const auto& c:studio_.clips)if(c.pattern==selected_&&studio_.tracks[c.route].audio!=bool(v))ok=false;if(ok){a.source=v;edit=true;}else feedback_=FeedbackCode::WrongRoute;}
            else if(i==SampleFile){if(v<=int(bank_.size()))a.sample=v?bank_[v-1].name:"";edit=true;}
            else if(i==ReloadWav&&v){raw(i,0);wavReload_=true;}
            else if(i==Gain){a.gain=v;edit=true;}
            else if(i==Pan){a.pan=v;edit=true;}
            else if(i==TrimStart){a.trimStart=std::min(v,a.trimEnd-1);edit=true;}
            else if(i==TrimEnd){a.trimEnd=std::max(v,a.trimStart+1);edit=true;}
            else if(i==FitWav&&v){raw(i,0);int f=findWav(bank_,a.sample);if(f>=0){double ticks=bank_[f].frames.size()/double(bank_[f].rate)*(a.trimEnd-a.trimStart)/100.*bpm_.load()*Ticks/60.;edit=resizeTo(std::max(1,int(std::ceil(ticks/a.unit()))));}}
            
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
            else if((i>=SongCell&&i<PianoCell)||(i>=SongHit2&&i<SongVisual)){
                bool second=i>=SongHit2;int j=i-(second?SongHit2:SongCell),col=j%8+(second?8:0),route=songRoute(j/8),t=songTime(col);raw(TrackFocus,j/8+1);
                cursorTick_=t;int found=studio_.clipAt(route,t,songZoom());
                if(found>=0){clipSelected_=found;feedback_=FeedbackCode::Edited;}
                else if(v&&getInt(ClipTool)==1){if(insert(route,t/songGrid()*songGrid())){clipSelected_=int(studio_.clips.size())-1;edit=true;feedback_=FeedbackCode::Edited;}else feedback_=FeedbackCode::Overlap;}
                else clipSelected_=-1;
            }else if(i>=PianoCell&&i<RouteLabel){
                int j=i-PianoCell,t=pianoTime(j%8),pitch=pianoPitch(j/8);int found=a.noteAt(t,pitch,grid());
                if(getBool(PianoEdit)){if(found>=0){pianoTick_=a.notes[found].start;pianoPitch_=pitch;}}
                else if(a.cell(t,pitch,grid(),grid()*getInt(Duration),v)){edit=true;feedback_=FeedbackCode::Edited;if(v){pianoTick_=t;pianoPitch_=pitch;}else pianoTick_=pianoPitch_=-1;}
            }

            sync();
        }
        if(edit)reset_=true;
        requestDisplayUpdate();
    }
    void saveExtraState(std::vector<uint8_t>& out)override{
        std::lock_guard<std::mutex> lock(mutex_);out=studioState(studio_,selected_);
        for(int v:{pianoTick_+1,pianoPitch_+1,clipSelected_+1,cursorTick_,getInt(SongPort),getInt(TrackFocus),getInt(SongPage),getInt(SongZoom),getInt(SongGrid),getInt(FocusStep),getInt(PianoPage),getInt(StepPage),getInt(Octave)}){
            for(int j=0;j<4;++j)out.push_back(uint8_t(uint32_t(v)>>(8*j)));
        }out.insert(out.end(),{'U','I','1','2'});
    }
    void loadExtraState(const uint8_t* d,size_t n)override{
        std::lock_guard<std::mutex> lock(mutex_);recorder_.requestStop();recordRequest_=-1;
        bool ui=n>=56&&std::memcmp(d+n-4,"UI12",4)==0;size_t modelLen=ui?n-56:n;
        if(!readStudio(studio_,selected_,d,modelLen))return;
        clipSelected_=pianoTick_=pianoPitch_=-1;cursorTick_=0;
        if(ui){size_t off=modelLen;auto get=[&](){uint32_t v=0;for(int j=0;j<4;++j)v|=uint32_t(d[off++])<<(8*j);return int(std::min(v,uint32_t(MaxBars*Bar)));};
            pianoTick_=get()-1;pianoPitch_=get()-1;clipSelected_=get()-1;cursorTick_=get();
            for(int p:{SongPort,TrackFocus,SongPage,SongZoom,SongGrid,FocusStep,PianoPage,StepPage,Octave})raw(p,std::clamp(get(),int(param(p).min),int(param(p).max)));
            if(!clipValid())clipSelected_=-1;
        }
        sync();reset_=true;wavReload_=true;refresh_=true;
    }
    bool formatValue(int i,float,std::string& value)override{
        if(i==Ready){switch(state_.load()){case State::Starting:value="Starting";break;case State::Ready:value="ALSA ready";break;case State::Unavailable:value="No ALSA";break;case State::Fault:value="MIDI fault";break;}return true;}
        if(i==HostStatus){value=std::array<const char*,5>{"No callback","No clock","Stopped","Playing","Clock invalid"}[hostStatus_.load()];return true;}
        if(i==SubA||i==SubB){int c=i==SubA?subscribersA_.load():subscribersB_.load();value=c<0?"Unknown":std::to_string(c);return true;}
        if(i==Sent||i==SendErrors){value=std::to_string(i==Sent?sent_.load():sendErrors_.load());return true;}
        if(i==Mode){value=std::array<const char*,3>{"PATTERN","SONG","PATTERN"}[getInt(i)];return true;}
        if(i==Grid){value=std::array<const char*,8>{"1/4","1/8","1/16","1/32","1/4T","1/8T","1/16T","1/32T"}[getInt(i)];return true;}
        if(i==SongGrid||i==SongZoom){value=getInt(i)==0?"Bar":std::array<const char*,8>{"1/4","1/8","1/16","1/32","1/4T","1/8T","1/16T","1/32T"}[getInt(i)-1];return true;}
        if(i==SongPort){int n=getInt(i)*8+1;value=std::to_string(n)+"-"+std::to_string(n+7);return true;}
        if(i==Source){value=std::array<const char*,3>{"MIDI","Sampler","Linear WAV"}[getInt(i)];return true;}
        if(i==SampleFile){std::lock_guard<std::mutex> lock(mutex_);auto& p=studio_.patterns[selected_];value=p.sample.empty()?"No WAV":std::filesystem::path(p.sample).filename().string()+(findWav(bank_,p.sample)<0?" (missing)":"");return true;}
        if(i==AudioStatus){value=std::to_string(getInt(i))+" WAV loaded";return true;}
        if(i==Octave){value=std::to_string(getInt(i)-1);return true;}
        if(i==StepPort||i==PianoPort||i==SongPort||i==LivePort){value=getInt(i)?"Jerzy B":"Jerzy A";return true;}
        if(i==SongGroup){value=getInt(i)?"9-16":"1-8";return true;}
        if(i==StepSelect||i==PianoSelect||i==SongSelect||i==ExportSelect){value="P"+std::to_string(getInt(i));return true;}
        if(i==PianoPage){value=std::to_string(((getInt(i)-1)*8*grid())/Bar+1)+":"+std::to_string((((getInt(i)-1)*8*grid())%Bar)/grid()+1);return true;}
        if(i==SongPage){value=timeText(songTime(0))+" - "+timeText(songTime(8));return true;}
        if(i==Duration){value=std::to_string(getInt(i))+" cells";return true;}
        if(i==ExportBars&&getInt(i)==0){value="Full";return true;}
        if((i>=StepPitch&&i<SongCell)||i==FocusPitch){int p=getInt(i);value=std::array<const char*,12>{"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"}[p%12]+std::to_string(p/12-1);return true;}
        if((i>=SongCell&&i<PianoCell)||(i>=SongHit2&&i<SongVisual)){std::lock_guard<std::mutex> lock(mutex_);bool second=i>=SongHit2;int j=i-(second?SongHit2:SongCell);value=songLabels_[j/8*16+j%8+(second?8:0)];return true;}
        if(i==ClipInfo||i==SongWav||i==CursorInfo){std::lock_guard<std::mutex> lock(mutex_);
            if(i==SongWav)value=songWav_.empty()?"Choose WAV in AUDIO":std::filesystem::path(songWav_).filename().string();
            else if(i==CursorInfo)value=timeText(cursorTick_);
            else if(!clipValid())value="No clip";
            else {const auto& c=studio_.clips[clipSelected_];value=(c.audio()?std::filesystem::path(c.sample).filename().string():"P"+std::to_string(c.pattern+1))+" | "+timeText(c.start)+" / "+std::to_string(studio_.duration(c))+" ticks";}return true;}
        if(i==RecState){value=std::array<const char*,10>{"Ready","Preparing","Armed / PLAY","Recording","Finishing","Saving WAV","Saved to Song","Write error","WAV saved only","Memory limit"}[recorder_.state.load()];return true;}
        if(i==InputPeak){value=std::to_string(getInt(i))+"%";return true;}
        if(i==PatternSampleName){std::lock_guard<std::mutex> l(mutex_);const auto& p=studio_.patterns[selected_];value=p.source?(p.sample.empty()?"Choose WAV":std::filesystem::path(p.sample).filename().string()):studio_.routeName(p.route());return true;}
        if(i>=BrowserFileBase&&i<BrowserPickBase){std::lock_guard<std::mutex> l(mutex_);int n=(getInt(BrowserPage)-1)*8+i-BrowserFileBase;std::error_code e;value=n<int(browseEntries_.size())?(std::filesystem::is_directory(browseEntries_[n],e)?"[DIR] ":"")+browseEntries_[n].filename().string():"";return true;}
        if(i==SongStatus){value=std::array<const char*,3>{"Ready","Playing","Ended"}[songStatus_.load()];return true;}
        if(i==TrackMidi){int m=getInt(i);value=std::string(m>=16?"B":"A")+":"+std::to_string(m%16+1);return true;}
        if(i==TrackAudio){value=getBool(i)?"Audio":"MIDI";return true;}
        if(i==TrackAlias){value=aliases()[getInt(i)];return true;}
        if(i==LengthView||i==SongLengthRead||i==LoopStartRead||i==LoopEndRead){value=std::to_string(getInt(i));return true;}
        if(i==PianoFocusView){std::lock_guard<std::mutex> lock(mutex_);auto& p=studio_.patterns[selected_];int n=getPianoFocus(p);value=n<0?"Select note":std::to_string(p.notes[n].pitch)+" / V"+std::to_string(p.notes[n].vel);return true;}
        if(i==BrowserEntry||i==BrowserDir||i==BrowserStatus){std::lock_guard<std::mutex> lock(mutex_);if(i==BrowserDir)value=browseDir_.string();else if(i==BrowserStatus)value=std::to_string(browseEntries_.size())+" items";else {int n=(getInt(BrowserPage)-1)*8+getInt(BrowserEntry)-1;value=n<int(browseEntries_.size())?browseEntries_[n].filename().string():"Empty";}return true;}
        if((i>=RouteLabel&&i<StepPage)||i==PatternTarget||i==NameRoute||i==SongTitle){
            std::lock_guard<std::mutex> lock(mutex_);value=i==SongTitle?studio_.title:i==PatternTarget&&getInt(i)>=32?"Internal WAV":i>=RouteLabel&&i<StepPage?(studio_.tracks[getInt(i)].audio?"AUD ":"MIDI ")+studio_.trackName(getInt(i)):studio_.routeName(getInt(i));return true;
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
        bool loop=t.cycling&&t.cycleEndPpq>t.cycleStartPpq;
        Block block{enabled&&t.valid&&t.playing&&(mode==1||t.ppqValid)&&t.tempoValid,t.ppqPos,ctx.numFrames*t.bpm/(60.0*ctx.sampleRate),loop?t.cycleStartPpq:0.,loop?t.cycleEndPpq:0.};
        if(mode!=clockMode_){songClock_.clear();clockMode_=mode;}
        if(mode==1&&!live)block=songClock_.unwrap(block);
        const float* inL=ctx.numInputs>=2&&ctx.inputs?ctx.inputs[0]:nullptr;
        const float* inR=ctx.numInputs>=2&&ctx.inputs?ctx.inputs[1]:nullptr;
        recorder_.capture(mode==1&&!live&&block.playing,block.position*Ticks,block.length*Ticks,int(ctx.sampleRate),inL,inR,ctx.numFrames);
        raw(RecState,recorder_.state.load());
        bool monitor=getBool(InputMonitor);float peak=0;
        if(ctx.outputs&&ctx.numOutputs>=2&&ctx.outputs[0]&&ctx.outputs[1])for(int j=0;j<ctx.numFrames;++j){
            float a=inL&&std::isfinite(inL[j])?inL[j]:0.f,b=inR&&std::isfinite(inR[j])?inR[j]:0.f;
            peak=std::max(peak,std::max(std::abs(a),std::abs(b)));ctx.outputs[0][j]=monitor?a:0.f;ctx.outputs[1][j]=monitor?b:0.f;
        }
        raw(InputPeak,int(std::clamp(peak,0.f,1.f)*100));
        std::unique_lock<std::mutex> lock(mutex_,std::try_to_lock);
        if(!lock.owns_lock())return;
        int selected=selected_;
        if(reset_.exchange(false)||mode!=wasMode_||selected!=wasSelect_||live!=wasLive_||trans!=wasTranspose_||lp!=wasLivePort_||lc!=wasLiveChannel_){player_.stop(emit);audio_.stop();clearLive(emit);}
        wasMode_=mode;wasSelect_=selected;wasLive_=live;wasTranspose_=trans;wasLivePort_=lp;wasLiveChannel_=lc;
        if(live){
            for(int i=StepLED;i<FocusStep;++i){raw(i,0);}for(int i=0;i<8;++i)raw(SongLED2+i,0);
            player_.stop(emit);audio_.stop();songClock_.clear();
            if(!enabled)clearLive(emit);
            else for(int i=0;i<ctx.numMidiEvents;++i){
                auto& e=ctx.midi[i];if(e.size<3)continue;
                int k=e.data[0]&0xf0,p=e.data[1]&127,idx=(e.data[0]&15)*128+p;if(k!=0x90&&k!=0x80)continue;
                if(liveOn_[idx]){auto m=live_[idx];m.status=(m.status&15)|0x80;m.data2=0;emit(m);liveOn_[idx]=false;}
                if(k==0x90&&e.data[2]){live_[idx]={uint8_t(lp),uint8_t(0x90|lc),uint8_t(std::clamp(p+trans,0,127)),e.data[2]};liveOn_[idx]=true;emit(live_[idx]);}
            }
        }else{
            double shown=block.position;
            if(mode==1){
                songStatus_=block.playing?1:0;
                songSlices(block,studio_,ctx.numFrames,[&](SongSlice slice){
                    if(slice.block.playing)shown=slice.block.position;
                    else if(block.playing&&recorder_.state.load()!=SongRecorder::Recording)songStatus_=2;
                    player_.process(slice.block,studio_,selected,true,trans,emit);
                    if(ctx.outputs&&ctx.numOutputs>=2)audio_.process(slice.block,studio_,selected,true,trans,bank_,ctx.sampleRate,ctx.outputs[0]+slice.offset,ctx.outputs[1]+slice.offset,slice.count);
                    if(slice.releaseAfter){player_.stop(emit);audio_.stop();}
                });
            }else{
                songStatus_=0;player_.process(block,studio_,selected,false,trans,emit);
                if(ctx.outputs&&ctx.numOutputs>=2)audio_.process(block,studio_,selected,false,trans,bank_,ctx.sampleRate,ctx.outputs[0],ctx.outputs[1],ctx.numFrames);
            }
            int tick=block.playing&&songStatus_.load()!=2&&std::isfinite(shown)&&shown>=0&&shown<1e6?int(shown*Ticks):-1;
            int local=tick>=0?tick%studio_.patterns[selected].length:-1;
            int stepIndex=local>=0?local/grid()-(getInt(StepPage)-1)*32:-1;
            int pianoIndex=local>=0?local/grid()-(getInt(PianoPage)-1)*8:-1;
            int songIndex=tick>=0?tick/songZoom()-(getInt(SongPage)-1)*8:-1;
            raw(PlayPosition,stepIndex>=0&&stepIndex<32?stepIndex+1:0);
            for(int i=0;i<32;++i)raw(StepLED+i,mode!=1&&i==stepIndex);
            for(int i=0;i<8;++i){raw(PianoLED+i,mode!=1&&i==pianoIndex);raw(SongLED+i,mode==1&&i==songIndex);raw(SongLED2+i,mode==1&&i+8==songIndex);}
        }
        if(panic)preview_.stop();
        if(ctx.outputs&&ctx.numOutputs>=2)preview_.process(bank_,ctx.sampleRate,ctx.outputs[0],ctx.outputs[1],ctx.numFrames);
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
