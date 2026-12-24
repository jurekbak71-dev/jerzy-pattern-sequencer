#pragma once
#include "scheduler.hpp"
#include <array>
#include <vector>
#include <limits>
#include <cstddef>
#include <string>

namespace jerzy {
constexpr int Ticks=960, Beat16=240, Bar=3840, MaxBars=4096, MaxPatterns=128, MaxNotes=16384, MaxClips=4096;
struct StudioNote { int start,len,pitch,vel; };
struct StudioPattern {
    bool piano=false, mute=false;
    int port=0,channel=0,length=32*Beat16,velocity=90,swing=0,chance=100;
    std::array<int,32> pitch{}; std::array<bool,32> active{};
    std::vector<StudioNote> notes;
    StudioPattern(){pitch.fill(60);}
    void rebuild(){
        if(piano)return;
        notes.clear();
        for(int i=0;i<32;++i)if(active[i]&&i*Beat16<length)
            notes.push_back({i*Beat16+(i%2)*Beat16*swing/100,120,pitch[i],velocity});
    }
    void sort(){std::sort(notes.begin(),notes.end(),[](auto a,auto b){return a.start<b.start||(a.start==b.start&&a.pitch<b.pitch);});}
    void resize(int n){
        length=n;
        if(!piano){rebuild();return;}
        notes.erase(std::remove_if(notes.begin(),notes.end(),[&](auto v){return v.start>=length;}),notes.end());
        for(auto& note:notes)note.len=std::min(note.len,length-note.start);
    }
    int route()const{return port*16+channel;}
    int noteAt(int t,int pitchValue,int width)const{
        for(size_t i=0;i<notes.size();++i){const auto& n=notes[i];if(n.pitch==pitchValue&&n.start<t+width&&n.start+n.len>t)return int(i);}
        return -1;
    }
    bool cell(int t,int p,int width,int duration,bool set){
        if(!piano||t<0||t>=length||p<0||p>127)return false;
        int n=noteAt(t,p,width);
        if(!set){if(n<0)return false;notes.erase(notes.begin()+n);return true;}
        if(n>=0||notes.size()>=MaxNotes)return false;
        notes.push_back({t,std::min(duration,length-t),p,velocity});sort();return true;
    }
};
struct StudioClip {int pattern, start;};
struct Studio {
    std::vector<StudioPattern> patterns;
    std::vector<StudioClip> clips;
    Studio(){add(false);add(true);}
    int add(bool piano){
        if(patterns.size()>=MaxPatterns)return -1;
        StudioPattern p;p.piano=piano;p.length=piano?Bar:32*Beat16;
        patterns.push_back(std::move(p));return int(patterns.size())-1;
    }
    bool valid(int i)const{return i>=0&&i<int(patterns.size());}
    int pick(int i,bool piano)const{if(valid(i)&&patterns[i].piano==piano)return i;for(int j=0;j<int(patterns.size());++j)if(patterns[j].piano==piano)return j;return -1;}
    int clipAt(int route,int start)const{
        for(size_t i=0;i<clips.size();++i){auto c=clips[i];const auto& p=patterns[c.pattern];if(p.route()==route&&c.start<start+Bar&&c.start+p.length>start)return int(i);}
        return -1;
    }
    bool place(int id,int route,int start){
        if(!valid(id)||clips.size()>=MaxClips||start<0||start%Bar||start>=MaxBars*Bar)return false;
        const auto& p=patterns[id];if(p.route()!=route||p.length>MaxBars*Bar-start)return false;
        for(auto c:clips){const auto& other=patterns[c.pattern];if(other.route()==route&&c.start<start+p.length&&c.start+other.length>start)return false;}
        clips.push_back({id,start});return true;
    }
    bool erase(int route,int start){int i=clipAt(route,start);if(i<0)return false;clips.erase(clips.begin()+i);return true;}
};
inline uint32_t chanceHash(int absolute,int pitch,int id) {
    uint32_t h=uint32_t(absolute)*0x9e3779b9u+uint32_t(pitch)*0x85ebca6bu+uint32_t(id)*0xc2b2ae35u+0x27d4eb2du;
    h^=h>>16;h*=0x7feb352du;h^=h>>15;h*=0x846ca68bu;return h^(h>>16);
}
inline bool plays(const StudioPattern& p,const StudioNote& n,int base,int id){return !p.mute&&int(chanceHash(base+n.start,n.pitch,id)%100)<p.chance;}
inline std::vector<uint8_t> studioState(const Studio& s,int step,int piano){
    std::vector<uint8_t> out{'J','F','S','7'};
    auto put=[&](int v){for(int i=0;i<4;++i)out.push_back(uint8_t(uint32_t(v)>>(8*i)));};
    put(step);put(piano);put(int(s.patterns.size()));put(int(s.clips.size()));
    for(auto& p:s.patterns){
        for(int v:{int(p.piano),int(p.mute),p.port,p.channel,p.length,p.velocity,p.swing,p.chance})put(v);
        for(int i=0;i<32;++i){put(p.pitch[i]);put(p.active[i]);}
        put(int(p.piano?p.notes.size():0));
        if(p.piano)for(auto n:p.notes)for(int v:{n.start,n.len,n.pitch,n.vel})put(v);
    }
    for(auto c:s.clips){put(c.pattern);put(c.start);}
    return out;
}
inline bool readStudio(Studio& dest,int& step,int& piano,const uint8_t* d,size_t n){
    if(n<20||d[0]!='J'||d[1]!='F'||d[2]!='S'||d[3]!='7')return false;
    size_t i=4;bool ok=true;
    auto get=[&](){if(i+4>n){ok=false;return -1;}uint32_t v=0;for(int k=0;k<4;++k)v|=uint32_t(d[i++])<<(8*k);if(v>uint32_t(std::numeric_limits<int>::max())){ok=false;return -1;}return int(v);};
    int a=get(),b=get(),np=get(),nc=get();
    if(np<2||np>MaxPatterns||nc<0||nc>MaxClips)return false;
    Studio s;s.patterns.clear();
    for(int k=0;k<np;++k){
        StudioPattern p;int type=get(),mute=get();
        if(type<0||type>1||mute<0||mute>1)return false;
        p.piano=type;p.mute=mute;p.port=get();p.channel=get();p.length=get();p.velocity=get();p.swing=get();p.chance=get();
        if(p.port<0||p.port>1||p.channel<0||p.channel>15||p.length<1||p.length>MaxBars*Bar||
            (p.piano?p.length%Bar:p.length%Beat16||p.length>32*Beat16)||p.velocity<1||p.velocity>127||p.swing<0||p.swing>50||p.chance<0||p.chance>100)return false;
        for(int j=0;j<32;++j){int v=get(),on=get();if(v<0||v>127||on<0||on>1)return false;p.pitch[j]=v;p.active[j]=on;}
        int nn=get();if(nn<0||nn>MaxNotes||(!p.piano&&nn))return false;
        for(int j=0;j<nn;++j){StudioNote t{get(),get(),get(),get()};if(t.start<0||t.start>=p.length||t.len<1||t.len>p.length-t.start||t.pitch<0||t.pitch>127||t.vel<1||t.vel>127)return false;p.notes.push_back(t);}
        p.sort();p.rebuild();s.patterns.push_back(std::move(p));
    }
    for(int k=0;k<nc;++k){int id=get(),start=get();if(!s.valid(id)||start<0||start%Bar||start>=MaxBars*Bar)return false;s.clips.push_back({id,start});}
    if(!ok||i!=n||!s.valid(a)||!s.valid(b)||s.patterns[a].piano||!s.patterns[b].piano)return false;
    dest=std::move(s);step=a;piano=b;return true;
}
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
    void collect(const StudioPattern& p,int id,int base,double a,double b,int transpose){
        auto it=std::lower_bound(p.notes.begin(),p.notes.end(),a-base-1e-8,[](const auto& n,double t){return n.start<t;});
        for(;it!=p.notes.end()&&base+it->start<b-1e-8;++it){
            if(count_==events_.size())break;
            if(!plays(p,*it,base,id))continue;
            double on=base+it->start;
            events_[count_++]={on,double(base+std::min(p.length,it->start+it->len)),{uint8_t(p.port),uint8_t(0x90|p.channel),uint8_t(std::clamp(it->pitch+transpose,0,127)),uint8_t(it->vel)}};
        }
    }
public:
    template<class Emit> void stop(Emit emit){release(emit);clock_.clear();}
    template<class Emit> void process(Block block,const Studio& s,int selection,bool song,int transpose,Emit emit){
        clock_.process(block,[&](double from,double to){
            double a=from*Ticks,b=to*Ticks;count_=0;
            if(song){
                for(auto c:s.clips){const auto& p=s.patterns[c.pattern];if(c.start>=b||c.start+p.length<=a)continue;collect(p,c.pattern,c.start,a,b,transpose);}
            }else if(s.valid(selection)){
                const auto& p=s.patterns[selection];
                // Clamp transport positions to an integer range used by the project.
                if(a<1e9)for(int base=int(a/p.length)*p.length;base<b&&base<1e9;base+=p.length)collect(p,selection,base,a,b,transpose);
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
