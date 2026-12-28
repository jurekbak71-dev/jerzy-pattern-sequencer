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
// Absolute musical durations, independent of the editor snap/grid.
constexpr std::array<int,21> NoteTicks{40,60,80,120,160,180,240,320,360,480,640,720,960,1280,1440,1920,2560,2880,3840,5760,7680};
constexpr std::array<const char*,21> NoteNames{"1/64T","1/64","1/32T","1/32","1/16T","1/32.","1/16","1/8T","1/16.","1/8","1/4T","1/8.","1/4","1/2T","1/4.","1/2","1/1T","1/2.","1/1","1/1.","2/1"};
inline int nearestDuration(int ticks){int best=0;for(int i=1;i<int(NoteTicks.size());++i)if(std::abs(NoteTicks[i]-ticks)<std::abs(NoteTicks[best]-ticks))best=i;return best+1;}
inline int padStep(int note,int base,int bank,int width){int index=note-base;if(index<0||index>=16)return -1;int col=index+16*bank;return col<width?col:-1;}
struct StudioNote { int start,len,pitch,vel; };
struct StudioPattern {
    bool mute=false;
    int grid=2,source=0,gain=100,pan=50,trimStart=0,trimEnd=100;
    std::string sample;
    int unit()const{return GridTicks[grid];}
    void setVelocity(int v){velocity=std::clamp(v,1,127);}
    bool noteVelocity(int index,int v){if(index<0||index>=int(notes.size()))return false;notes[index].vel=std::clamp(v,1,127);return true;}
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
    int onset(int t,int pitchValue)const{
        for(size_t i=0;i<notes.size();++i)if(notes[i].pitch==pitchValue&&notes[i].start>=t&&notes[i].start<t+unit())return int(i);
        return -1;
    }
    bool noteLength(int index,int duration){
        if(index<0||index>=int(notes.size())||duration<1)return false;
        auto& n=notes[index];duration=std::min(duration,length-n.start);
        for(const auto& other:notes)if(other.pitch==n.pitch&&other.start>n.start)duration=std::min(duration,other.start-n.start);
        n.len=duration;return true;
    }
    bool laneStep(int t,int p,bool on,int duration=0){
        if(t<0||t>=length||p<0||p>127)return false;
        int n=onset(t,p);
        if(on){if(n>=0||notes.size()>=MaxNotes)return false;
            if(duration<=0)duration=unit()/2;
            duration=std::min(duration,length-t);
            for(auto& note:notes)if(note.pitch==p){if(note.start>t)duration=std::min(duration,note.start-t);else if(note.start<t&&note.start+note.len>t)note.len=t-note.start;}
            notes.push_back({t,duration,p,velocity});sort();return true;}
        if(n<0)return false;
        notes.erase(std::remove_if(notes.begin(),notes.end(),[&](auto x){return x.pitch==p&&x.start>=t&&x.start<t+unit();}),notes.end());return true;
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
struct StudioClip {
    int pattern,start,route,repeats=1;
    // Independent linear audio clips have no pattern. All positions are ticks.
    int span=0,offset=0,cycle=0,gain=100,pan=50;
    std::string sample;
    StudioClip(int p,int t,int r,int n=1):pattern(p),start(t),route(r),repeats(n){}
    bool audio()const{return pattern<0;}
};
struct Track {int midi=0;bool audio=false,mute=false,solo=false;std::string name;};
constexpr int Tracks=40;
struct Studio {
    std::vector<StudioPattern> patterns;
    std::vector<StudioClip> clips;
    std::array<std::string,MidiRoutes> instruments{};
    std::string title="Untitled";
    std::array<Track,Tracks> tracks{};
    bool manual=false,loop=false;
    int songLength=Bar*4,loopStart=0,loopEnd=0; // ticks; zero end = song end
    Studio(){for(int i=0;i<Tracks;++i){tracks[i].midi=i%MidiRoutes;tracks[i].audio=i>=32;}add(true);}
    bool audible(int row)const{if(row<0||row>=Tracks||tracks[row].mute)return false;bool solo=false;for(auto& t:tracks)solo|=t.solo;return !solo||tracks[row].solo;}
    int duration(const StudioClip& c)const{return c.span?c.span:int(std::min<int64_t>(MaxBars*Bar,int64_t(c.audio()?c.cycle:patterns[c.pattern].length)*c.repeats));}
    int endOf(const StudioClip& c)const{return int(std::min<int64_t>(MaxBars*Bar,int64_t(c.start)+duration(c)));}
    bool fits(const StudioClip& c,int ignore=-1)const{
        if(c.start<0||c.route<0||c.route>=Tracks||duration(c)<1||int64_t(c.start)+duration(c)>MaxBars*Bar)return false;
        for(int i=0;i<int(clips.size());++i)if(i!=ignore&&clips[i].route==c.route&&clips[i].start<endOf(c)&&endOf(clips[i])>c.start)return false;
        return true;
    }
    bool placeAudio(const std::string& sample,int row,int start,int length,int repeats=1){
        if(sample.empty()||row<0||row>=Tracks||!tracks[row].audio||length<1||repeats<1||repeats>128||clips.size()>=MaxClips||int64_t(length)*repeats>MaxBars*Bar)return false;
        StudioClip c(-1,start,row,repeats);c.sample=sample;c.cycle=length;c.span=length*repeats;
        if(!fits(c))return false;
        clips.push_back(std::move(c));return true;
    }
    bool moveClipTo(int i,int row,int to,bool copy=false){
        if(i<0||i>=int(clips.size())||row<0||row>=Tracks||(copy&&clips.size()>=MaxClips))return false;
        auto c=clips[i];if(c.audio()!=tracks[row].audio)return false;c.start=to;c.route=row;
        if(!fits(c,copy?-1:i))return false;
        if(copy)clips.push_back(std::move(c));else clips[i]=std::move(c);
        return true;
    }
    bool moveClip(int i,int to){return i>=0&&i<int(clips.size())&&moveClipTo(i,clips[i].route,to);}
    int adjacentClip(int row,int index,int direction)const{
        int pos=index>=0&&index<int(clips.size())&&clips[index].route==row?clips[index].start:(direction>0?-1:MaxBars*Bar);
        int result=-1;for(int k=0;k<int(clips.size());++k)if(clips[k].route==row&&((direction>0&&clips[k].start>pos)||(direction<0&&clips[k].start<pos))){
            if(result<0||(direction>0?clips[k].start<clips[result].start:clips[k].start>clips[result].start))result=k;
        }return result;
    }
    bool trimClip(int i,int left,int right){
        if(i<0||i>=int(clips.size()))return false;
        auto c=clips[i];int len=duration(c);if(left<0||left>=len||int64_t(len)-left+right<1||int64_t(len)-left+right>MaxBars*Bar)return false;
        c.start+=left;c.offset=(c.offset+left)%(c.audio()?c.cycle:patterns[c.pattern].length);c.span=len-left+right;
        if(!fits(c,i))return false;
        clips[i]=std::move(c);return true;
    }
    bool splitClip(int i,int at){
        if(i<0||i>=int(clips.size())||clips.size()>=MaxClips)return false;
        auto c=clips[i];int delta=at-c.start,len=duration(c);if(delta<=0||delta>=len)return false;
        clips[i].span=delta;c.start=at;c.offset=(c.offset+delta)%(c.audio()?c.cycle:patterns[c.pattern].length);c.span=len-delta;clips.push_back(std::move(c));return true;
    }
    bool duplicateClip(int i){if(i<0||i>=int(clips.size())||clips.size()>=MaxClips)return false;auto c=clips[i];c.start=endOf(c);if(!fits(c))return false;clips.push_back(std::move(c));return true;}

    int trackEnd(int row)const{int e=0;for(const auto& c:clips)if(c.route==row)e=std::max(e,endOf(c));return e;}
    int end()const{if(manual)return songLength;int e=0;for(const auto& c:clips)e=std::max(e,endOf(c));return e;}
    int loopLast()const{return loopEnd?std::min(end(),loopEnd):end();}
    int loopFirst()const{return std::clamp(loopStart,0,std::max(0,loopLast()-1));}
    bool compatible(int id,int row)const{return valid(id)&&row>=0&&row<Tracks&&(patterns[id].source!=0)==tracks[row].audio;}
    std::string trackName(int row)const{if(row<0||row>=Tracks)return "?";const auto& t=tracks[row];return t.name.empty()?(t.audio?"Audio "+std::to_string(row+1):routeName(t.midi)):t.name;}
    bool append(int id,int row,int repeats){return place(id,row,trackEnd(row),repeats);}

    int add(bool shortPattern){
        if(patterns.size()>=MaxPatterns)return -1;
        StudioPattern p;p.length=shortPattern?32*Beat16:Bar;
        patterns.push_back(std::move(p));return int(patterns.size())-1;
    }
    bool valid(int i)const{return i>=0&&i<int(patterns.size());}
    int clipAt(int route,int start,int width=Bar)const{
        for(size_t i=0;i<clips.size();++i){const auto& c=clips[i];if(c.route==route&&c.start<start+width&&endOf(c)>start)return int(i);}
        return -1;
    }
    bool place(int id,int route,int start,int repeats=1){
        if(!valid(id)||route<0||route>=Tracks||clips.size()>=MaxClips||start<0||start>=MaxBars*Bar)return false;
        const auto& p=patterns[id];if(repeats<1||repeats>128||int64_t(p.length)*repeats>MaxBars*Bar-start)return false;
        for(const auto& c:clips){if(c.route==route&&c.start<start+p.length*repeats&&endOf(c)>start)return false;}
        clips.push_back({id,start,route,repeats});return true;
    }
    bool canResize(int id,int length)const{if(!valid(id)||length<1||length>MaxBars*Bar)return false;
        for(const auto& c:clips)if(c.pattern==id){int64_t end=int64_t(c.start)+(c.span?c.span:int64_t(length)*c.repeats);if(end>MaxBars*Bar)return false;
            for(const auto& o:clips)if(o.route==c.route&&o.start!=c.start){int64_t other=int64_t(o.start)+(o.pattern==id&&!o.span?int64_t(length)*o.repeats:duration(o));if(c.start<other&&o.start<end)return false;}}
        return true;}
    bool resizePattern(int id,int length){if(!canResize(id,length))return false;patterns[id].resize(length);for(auto& c:clips)if(c.pattern==id)c.offset%=length;return true;}
    bool erase(int route,int start,int width=Bar){int i=clipAt(route,start,width);if(i<0)return false;clips.erase(clips.begin()+i);return true;}
    // Route names are saved with the song, independent of host enumeration.
    std::string routeName(int route)const{if(route<0||route>=MidiRoutes)return "?";return instruments[route].empty()?std::string(1,char('A'+route/16))+":"+std::to_string(route%16+1):instruments[route];}
};
inline uint32_t chanceHash(int absolute,int pitch,int id) {
    uint32_t h=uint32_t(absolute)*0x9e3779b9u+uint32_t(pitch)*0x85ebca6bu+uint32_t(id)*0xc2b2ae35u+0x27d4eb2du;
    h^=h>>16;h*=0x7feb352du;h^=h>>15;h*=0x846ca68bu;return h^(h>>16);
}
inline bool plays(const StudioPattern& p,const StudioNote& n,int base,int id){return !p.mute&&int(chanceHash(base+n.start,n.pitch,id)%100)<p.chance;}
inline std::vector<uint8_t> studioState(const Studio& s,int selection){
    std::vector<uint8_t> out{'J','F','S','C'};
    auto put=[&](int v){for(int i=0;i<4;++i)out.push_back(uint8_t(uint32_t(v)>>(8*i)));};
    auto str=[&](const std::string& v,size_t limit=64){int len=int(std::min(v.size(),limit));put(len);out.insert(out.end(),v.begin(),v.begin()+len);};
    put(selection);put(int(s.patterns.size()));put(int(s.clips.size()));str(s.title);for(auto& x:s.instruments)str(x);
    for(auto& p:s.patterns){
        for(int v:{int(p.mute),p.port,p.channel,p.length,p.velocity,p.swing,p.chance,p.grid,p.source,p.gain,p.pan,p.trimStart,p.trimEnd}){put(v);}str(p.sample,512);
        for(int i=0;i<32;++i)put(p.pitch[i]);
        put(int(p.notes.size()));for(auto n:p.notes)for(int v:{n.start,n.len,n.pitch,n.vel})put(v);
    }
    for(auto c:s.clips){put(c.pattern+1);put(c.start);put(c.route);put(c.repeats);put(c.span);put(c.offset);put(c.cycle);put(c.gain);put(c.pan);str(c.sample,512);}for(auto& t:s.tracks){put(t.midi);put(t.audio);put(t.mute);put(t.solo);str(t.name);}put(s.manual);put(s.loop);put(s.songLength);put(s.loopStart);put(s.loopEnd);return out;
}
inline bool readStudio(Studio& dest,int& selection,const uint8_t* d,size_t n){
    if(n<20||d[0]!='J'||d[1]!='F'||d[2]!='S'||(d[3]!='8'&&d[3]!='9'&&d[3]!='A'&&d[3]!='B'&&d[3]!='C'))return false;
    bool old=d[3]=='8',fresh=d[3]=='A'||d[3]=='B'||d[3]=='C',linear=d[3]=='B'||d[3]=='C',wide=d[3]=='C';size_t i=4;bool ok=true;
    auto get=[&](){if(i+4>n){ok=false;return -1;}uint32_t v=0;for(int k=0;k<4;++k)v|=uint32_t(d[i++])<<(8*k);if(v>uint32_t(std::numeric_limits<int>::max())){ok=false;return -1;}return int(v);};
    auto str=[&](int limit=64){int len=get();if(len<0||len>limit||i+size_t(len)>n){ok=false;return std::string{};}std::string v(reinterpret_cast<const char*>(d+i),len);i+=len;return v;};
    int a=get(),np=get(),nc=get();
    if(np<1||np>MaxPatterns||nc<0||nc>MaxClips)return false;
    Studio s;s.patterns.clear();s.title=str();for(int k=0;k<(wide?MidiRoutes:32);++k)s.instruments[k]=str();
    for(int k=0;k<np;++k){
        StudioPattern p;int mute=get();if(mute<0||mute>1)return false;
        p.mute=mute;p.port=get();p.channel=get();p.length=get();p.velocity=get();p.swing=get();p.chance=get();if(!old){p.grid=get();p.source=get();p.gain=get();p.pan=get();p.trimStart=get();p.trimEnd=get();p.sample=str(fresh?512:64);if(p.grid<0||p.grid>7||p.source<0||p.source>2||p.gain<0||p.gain>100||p.pan<0||p.pan>100||p.trimStart<0||p.trimEnd>100||p.trimEnd<=p.trimStart)return false;}
        if(p.port<0||p.port>=(wide?MidiPorts:2)||p.channel<0||p.channel>15||p.length<1||p.length>MaxBars*Bar||p.velocity<1||p.velocity>127||p.swing<0||p.swing>50||p.chance<0||p.chance>100)return false;
        for(int j=0;j<32;++j){int v=get();if(v<0||v>127)return false;p.pitch[j]=v;}
        int nn=get();if(nn<0||nn>MaxNotes)return false;
        for(int j=0;j<nn;++j){StudioNote t{get(),get(),get(),get()};if(t.start<0||t.start>=p.length||t.len<1||t.len>p.length-t.start||t.pitch<0||t.pitch>127||t.vel<1||t.vel>127)return false;p.notes.push_back(t);}
        p.sort();s.patterns.push_back(std::move(p));
    }
    for(int k=0;k<nc;++k){
        int id=get(),start=get(),route=get(),repeats=old?1:get();if(linear)--id;
        if((!s.valid(id)&&!(linear&&id==-1))||start<0||start>=MaxBars*Bar||route<0||route>=Tracks||repeats<1||repeats>128)return false;
        StudioClip c(id,start,route,repeats);
        if(linear){c.span=get();c.offset=get();c.cycle=get();c.gain=get();c.pan=get();c.sample=str(512);}
        if(c.span<0||c.span>MaxBars*Bar||c.offset<0||c.cycle<0||c.gain<0||c.gain>100||c.pan<0||c.pan>100)return false;
        if(c.audio()&&(c.cycle<1||c.cycle>MaxBars*Bar||c.sample.empty()||!c.span))return false;
        if(c.offset>=(c.audio()?c.cycle:s.patterns[id].length)||!s.fits(c))return false;
        s.clips.push_back(std::move(c));
    }
    if(fresh){for(auto& t:s.tracks){t.midi=get();int au=get(),mu=get(),so=get();if(t.midi<0||t.midi>=(wide?MidiRoutes:32)||au<0||au>1||mu<0||mu>1||so<0||so>1)return false;t.audio=au;t.mute=mu;t.solo=so;t.name=str();}int man=get(),lo=get();s.songLength=get();s.loopStart=get();s.loopEnd=get();if(man<0||man>1||lo<0||lo>1||s.songLength<1||s.songLength>MaxBars*Bar||s.loopStart<0||s.loopStart>MaxBars*Bar||s.loopEnd<0||s.loopEnd>MaxBars*Bar)return false;s.manual=man;s.loop=lo;}
    if(!ok||i!=n||!s.valid(a))return false;

    dest=std::move(s);selection=a;return true;
}
class SongClock {
    double next=0;bool active=false;
public:
    // Song uses an independent musical timeline driven by actual audio blocks
    // and current MPC BPM. Host sequence wraps do not move song position.
    Block unwrap(Block b){if(!b.playing||!std::isfinite(b.length)||b.length<=0||b.length>.5){clear();b.playing=false;return b;}
        if(!active){next=0;active=true;}b.position=next;next+=b.length;b.loopStart=b.loopEnd=0;return b;}
    void clear(){active=false;next=0;}
};
struct SongSlice{Block block;int offset,count;bool releaseAfter;};
template<class Emit> void songSlices(Block b,const Studio& s,int frames,Emit emit){
    if(!b.playing||!std::isfinite(b.position)||!std::isfinite(b.length)||b.length<=0||frames<=0){emit(SongSlice{{false,0,0,0,0},0,frames,true});return;}
    double end=s.end()/double(Ticks),first=s.loopFirst()/double(Ticks),last=s.loopLast()/double(Ticks);
    bool loop=s.loop&&last>first;double step=b.length/frames;int cursor=0;
    while(cursor<frames){
        double absolute=b.position+cursor*step,pos=absolute;
        if(loop&&pos>=last)pos=first+std::fmod(pos-first,last-first);
        double limit=loop?last:end;
        if(pos>=limit-1e-10){emit(SongSlice{{false,pos,0,0,0},cursor,frames-cursor,true});break;}
        int n=std::min(frames-cursor,std::max(1,int(std::ceil((limit-pos)/step-1e-9))));
        bool boundary=pos+n*step>=limit-1e-10;
        // length truncated at exact tick boundary. Audio receives only n frames.
        emit(SongSlice{{true,pos,std::min(n*step,limit-pos),0,0},cursor,n,boundary});
        cursor+=n;
    }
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
    void collect(const StudioPattern& p,int id,int base,double a,double b,int transpose,int route,int limit=1000000000){
        auto it=std::lower_bound(p.notes.begin(),p.notes.end(),a-base-p.unit()/2-1e-8,[](const auto& n,double t){return n.start<t;});
        for(;it!=p.notes.end()&&base+it->start<b-1e-8;++it){
            if(count_==events_.size())break;
            if(!plays(p,*it,base,id))continue;
            int delay=(it->start/p.unit())%2?p.unit()*p.swing/100:0;
            double on=base+it->start+delay;if(on<a-1e-8||on>=b-1e-8||on>=base+p.length)continue;
            events_[count_++]={on,double(std::min(limit,base+std::min(p.length,it->start+delay+it->len))),{uint8_t(route/16),uint8_t(0x90|(route%16)),uint8_t(std::clamp(it->pitch+transpose,0,127)),uint8_t(it->vel)}};
        }
    }
public:
    template<class Emit> void stop(Emit emit){release(emit);clock_.clear();}
    template<class Emit> void process(Block block,const Studio& s,int selection,bool song,int transpose,Emit emit){
        clock_.process(block,[&](double from,double to){
            double a=from*Ticks,b=to*Ticks;count_=0;
            if(song){
                for(const auto& c:s.clips){if(c.audio())continue;const auto& p=s.patterns[c.pattern];if(p.source||s.tracks[c.route].audio||!s.audible(c.route)||c.start>=b||s.endOf(c)<=a)continue;int origin=c.start-c.offset;for(int base=origin+std::max(0,int((a-origin)/p.length))*p.length;base<b&&base<s.endOf(c);base+=p.length)collect(p,c.pattern,base,std::max(a,double(c.start)),std::min(b,double(s.endOf(c))),transpose,s.tracks[c.route].midi,s.endOf(c));}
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
