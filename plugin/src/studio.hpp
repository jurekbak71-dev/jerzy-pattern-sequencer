#pragma once
#include "scheduler.hpp"
#include <array>
#include <vector>
#include <limits>
#include <cstddef>
#include <string>

namespace jerzy {
constexpr int Ticks=960, Beat16=240, Bar=3840, MaxBars=4096, MaxPatterns=128, MaxNotes=16384, MaxClips=4096;
constexpr std::array<int,8> GridTicks{960,480,240,120,640,320,160,80};
struct StudioNote { int start,len,pitch,vel; };
struct StudioPattern {
    bool mute=false;
    int grid=2,source=0,gain=100,pan=50,trimStart=0,trimEnd=100;
    std::string sample;
    int unit()const{return GridTicks[grid];}
    void setVelocity(int v){velocity=v;for(auto& n:notes)n.vel=v;}
    int port=0,channel=0,length=32*Beat16,velocity=90,swing=0,chance=100;
    std::array<int,32> pitch{}; // last selected pitch in visible step bank
    std::vector<StudioNote> notes;
    StudioPattern(){pitch.fill(60);}
    void sort(){std::sort(notes.begin(),notes.end(),[](auto a,auto b){return a.start<b.start||(a.start==b.start&&a.pitch<b.pitch);});}
    void resize(int n){
        length=std::clamp(n,1,MaxBars*Bar);
        notes.erase(std::remove_if(notes.begin(),notes.end(),[&](auto v){return v.start>=length;}),notes.end());
        for(auto& note:notes)note.len=std::min(note.len,length-note.start);
    }
    int route()const{return port*16+channel;}
    int noteAt(int t,int pitchValue,int width)const{
        for(size_t i=0;i<notes.size();++i){const auto& n=notes[i];if(n.pitch==pitchValue&&n.start<t+width&&n.start+n.len>t)return int(i);}
        return -1;
    }
    int stepAt(int t)const{
        for(size_t i=0;i<notes.size();++i)if(notes[i].start>=t&&notes[i].start<t+unit())return int(i);
        return -1;
    }
    // Step editor projects the same note events. Disabling a step removes its
    // onsets (not notes which merely sustain through it). Pitch edits the first
    // onset, leaving other chord tones and off-grid notes in place.
    bool step(int t,int p,bool on){
        if(t<0||t>=length||p<0||p>127)return false;
        int n=stepAt(t);
        if(on){if(n>=0||notes.size()>=MaxNotes)return false;notes.push_back({t,std::min(unit()/2,length-t),p,velocity});sort();return true;}
        if(n<0)return false;
        notes.erase(std::remove_if(notes.begin(),notes.end(),[&](auto x){return x.start>=t&&x.start<t+unit();}),notes.end());return true;
    }
    bool stepPitch(int t,int p){int n=stepAt(t);if(n<0)return false;notes[n].pitch=p;sort();return true;}
    bool cell(int t,int p,int width,int duration,bool set){
        if(t<0||t>=length||p<0||p>127)return false;
        int n=noteAt(t,p,width);
        if(!set){if(n<0)return false;notes.erase(notes.begin()+n);return true;}
        if(n>=0||notes.size()>=MaxNotes)return false;
        duration=std::min(duration,length-t);
        for(auto v:notes)if(v.pitch==p&&v.start>t)duration=std::min(duration,v.start-t);
        notes.push_back({t,duration,p,velocity});sort();return true;
    }
};
struct StudioClip {int pattern, start, route, repeats=1;};
struct Studio {
    std::vector<StudioPattern> patterns;
    std::vector<StudioClip> clips;
    std::array<std::string,32> instruments{};
    std::string title="Untitled";
    Studio(){add(true);}
    int add(bool shortPattern){
        if(patterns.size()>=MaxPatterns)return -1;
        StudioPattern p;p.length=shortPattern?32*Beat16:Bar;
        patterns.push_back(std::move(p));return int(patterns.size())-1;
    }
    bool valid(int i)const{return i>=0&&i<int(patterns.size());}
    int clipAt(int route,int start,int width=Bar)const{
        for(size_t i=0;i<clips.size();++i){auto c=clips[i];const auto& p=patterns[c.pattern];if(c.route==route&&c.start<start+width&&c.start+p.length*c.repeats>start)return int(i);}
        return -1;
    }
    bool place(int id,int route,int start,int repeats=1){
        if(!valid(id)||route<0||route>=40||clips.size()>=MaxClips||start<0||start>=MaxBars*Bar)return false;
        const auto& p=patterns[id];if(repeats<1||repeats>128||int64_t(p.length)*repeats>MaxBars*Bar-start)return false;
        for(auto c:clips){const auto& other=patterns[c.pattern];if(c.route==route&&c.start<start+p.length*repeats&&c.start+other.length*c.repeats>start)return false;}
        clips.push_back({id,start,route,repeats});return true;
    }
    bool erase(int route,int start,int width=Bar){int i=clipAt(route,start,width);if(i<0)return false;clips.erase(clips.begin()+i);return true;}
    // Route names are saved with the song, independent of host enumeration.
    std::string routeName(int route)const{if(route>=32&&route<40)return "Audio "+std::to_string(route-31);if(route<0||route>=32)return "?";return instruments[route].empty()?std::string(route/16?"B":"A")+":"+std::to_string(route%16+1):instruments[route];}
};
inline uint32_t chanceHash(int absolute,int pitch,int id) {
    uint32_t h=uint32_t(absolute)*0x9e3779b9u+uint32_t(pitch)*0x85ebca6bu+uint32_t(id)*0xc2b2ae35u+0x27d4eb2du;
    h^=h>>16;h*=0x7feb352du;h^=h>>15;h*=0x846ca68bu;return h^(h>>16);
}
inline bool plays(const StudioPattern& p,const StudioNote& n,int base,int id){return !p.mute&&int(chanceHash(base+n.start,n.pitch,id)%100)<p.chance;}
inline std::vector<uint8_t> studioState(const Studio& s,int selection){
    std::vector<uint8_t> out{'J','F','S','9'};
    auto put=[&](int v){for(int i=0;i<4;++i)out.push_back(uint8_t(uint32_t(v)>>(8*i)));};
    auto str=[&](const std::string& v){int len=int(std::min<size_t>(v.size(),64));put(len);out.insert(out.end(),v.begin(),v.begin()+len);};
    put(selection);put(int(s.patterns.size()));put(int(s.clips.size()));str(s.title);for(auto& x:s.instruments)str(x);
    for(auto& p:s.patterns){
        for(int v:{int(p.mute),p.port,p.channel,p.length,p.velocity,p.swing,p.chance,p.grid,p.source,p.gain,p.pan,p.trimStart,p.trimEnd}){put(v);}str(p.sample);
        for(int i=0;i<32;++i)put(p.pitch[i]);
        put(int(p.notes.size()));for(auto n:p.notes)for(int v:{n.start,n.len,n.pitch,n.vel})put(v);
    }
    for(auto c:s.clips){put(c.pattern);put(c.start);put(c.route);put(c.repeats);}return out;
}
inline bool readStudio(Studio& dest,int& selection,const uint8_t* d,size_t n){
    if(n<20||d[0]!='J'||d[1]!='F'||d[2]!='S'||(d[3]!='8'&&d[3]!='9'))return false;
    bool old=d[3]=='8';size_t i=4;bool ok=true;
    auto get=[&](){if(i+4>n){ok=false;return -1;}uint32_t v=0;for(int k=0;k<4;++k)v|=uint32_t(d[i++])<<(8*k);if(v>uint32_t(std::numeric_limits<int>::max())){ok=false;return -1;}return int(v);};
    auto str=[&](){int len=get();if(len<0||len>64||i+size_t(len)>n){ok=false;return std::string{};}std::string v(reinterpret_cast<const char*>(d+i),len);i+=len;return v;};
    int a=get(),np=get(),nc=get();
    if(np<1||np>MaxPatterns||nc<0||nc>MaxClips)return false;
    Studio s;s.patterns.clear();s.title=str();for(auto& x:s.instruments)x=str();
    for(int k=0;k<np;++k){
        StudioPattern p;int mute=get();if(mute<0||mute>1)return false;
        p.mute=mute;p.port=get();p.channel=get();p.length=get();p.velocity=get();p.swing=get();p.chance=get();if(!old){p.grid=get();p.source=get();p.gain=get();p.pan=get();p.trimStart=get();p.trimEnd=get();p.sample=str();if(p.grid<0||p.grid>7||p.source<0||p.source>2||p.gain<0||p.gain>100||p.pan<0||p.pan>100||p.trimStart<0||p.trimEnd>100||p.trimEnd<=p.trimStart)return false;}
        if(p.port<0||p.port>1||p.channel<0||p.channel>15||p.length<1||p.length>MaxBars*Bar||p.velocity<1||p.velocity>127||p.swing<0||p.swing>50||p.chance<0||p.chance>100)return false;
        for(int j=0;j<32;++j){int v=get();if(v<0||v>127)return false;p.pitch[j]=v;}
        int nn=get();if(nn<0||nn>MaxNotes)return false;
        for(int j=0;j<nn;++j){StudioNote t{get(),get(),get(),get()};if(t.start<0||t.start>=p.length||t.len<1||t.len>p.length-t.start||t.pitch<0||t.pitch>127||t.vel<1||t.vel>127)return false;p.notes.push_back(t);}
        p.sort();s.patterns.push_back(std::move(p));
    }
    for(int k=0;k<nc;++k){int id=get(),start=get(),route=get(),repeats=old?1:get();if(!s.valid(id)||start<0||start>=MaxBars*Bar||route<0||route>=40||repeats<1||repeats>128||int64_t(s.patterns[id].length)*repeats>MaxBars*Bar-start)return false;s.clips.push_back({id,start,route,repeats});}
    if(!ok||i!=n||!s.valid(a))return false;
    dest=std::move(s);selection=a;return true;
}
class SongClock {
    double previous=0,offset=0,length=0;bool active=false;
public:
    Block unwrap(Block b){if(!b.playing||!std::isfinite(b.position)){active=false;offset=0;return b;} double span=b.loopEnd-b.loopStart; if(active){double expected=previous+length; if(span>=0.5&&previous>=b.loopEnd-length-0.01&&b.position<b.loopStart+length+0.01&&std::abs(b.position+span-expected)<0.05)offset+=span;else if(std::abs(b.position-expected)>0.2)offset=0;}else offset=0;previous=b.position;length=b.length;active=true;b.position+=offset;b.loopStart=b.loopEnd=0;return b;}
    void clear(){active=false;offset=0;}
};
class StudioPlayer{
    struct Event{double at,end;Message msg;};
    struct Voice{double end;Message msg;};
    std::array<Event,1024> events_{};
    std::array<Voice,1024> voices_{};
    size_t count_=0,active_=0;
    TransportWindow clock_;
    template<class Emit> void off(size_t i,Emit emit){auto m=voices_[i].msg;m.status=(m.status&15)|0x80;m.data2=0;emit(m);voices_[i]=voices_[--active_];}
    template<class Emit> void release(Emit emit){while(active_)off(active_-1,emit);}
    template<class Emit> void expired(double time,Emit emit){for(size_t i=0;i<active_;)if(voices_[i].end<=time+1e-8)off(i,emit);else ++i;}
    void collect(const StudioPattern& p,int id,int base,double a,double b,int transpose,int route){
        auto it=std::lower_bound(p.notes.begin(),p.notes.end(),a-base-p.unit()/2-1e-8,[](const auto& n,double t){return n.start<t;});
        for(;it!=p.notes.end()&&base+it->start<b-1e-8;++it){
            if(count_==events_.size())break;
            if(!plays(p,*it,base,id))continue;
            int delay=(it->start/p.unit())%2?p.unit()*p.swing/100:0;
            double on=base+it->start+delay;if(on<a-1e-8||on>=b-1e-8||on>=base+p.length)continue;
            events_[count_++]={on,double(base+std::min(p.length,it->start+delay+it->len)),{uint8_t(route/16),uint8_t(0x90|(route%16)),uint8_t(std::clamp(it->pitch+transpose,0,127)),uint8_t(it->vel)}};
        }
    }
public:
    template<class Emit> void stop(Emit emit){release(emit);clock_.clear();}
    template<class Emit> void process(Block block,const Studio& s,int selection,bool song,int transpose,Emit emit){
        clock_.process(block,[&](double from,double to){
            double a=from*Ticks,b=to*Ticks;count_=0;
            if(song){
                for(auto c:s.clips){const auto& p=s.patterns[c.pattern];if(p.source||c.route>=32||c.start>=b||c.start+p.length*c.repeats<=a)continue;for(int base=c.start+std::max(0,int((a-c.start)/p.length))*p.length;base<b&&base<c.start+p.length*c.repeats;base+=p.length)collect(p,c.pattern,base,a,b,transpose,c.route);}
            }else if(s.valid(selection)){
                const auto& p=s.patterns[selection];
                // Clamp transport positions to an integer range used by the project.
                if(!p.source&&a<1e9)for(int base=int(a/p.length)*p.length;base<b&&base<1e9;base+=p.length)collect(p,selection,base,a,b,transpose,p.route());
            }
            std::sort(events_.begin(),events_.begin()+count_,[](auto x,auto y){return x.at<y.at;});
            for(size_t j=0;j<count_;++j){
                auto e=events_[j];expired(e.at,emit);
                bool merged=false;
                for(size_t i=0;i<active_;++i){auto& v=voices_[i];if(v.msg.port==e.msg.port&&v.msg.status==e.msg.status&&v.msg.data1==e.msg.data1){v.end=std::max(v.end,e.end);merged=true;break;}}
                if(!merged&&active_<voices_.size()){emit(e.msg);voices_[active_++]={e.end,e.msg};}
            }
            // Half-open blocks: an off exactly on the boundary is processed next block.
            expired(b-1e-6,emit);
        },[&]{release(emit);});
    }
};
}
