#include "studio.hpp"
#include "studio_export.hpp"
#include <cassert>
#include <vector>
int main(){
    using namespace jerzy;Studio s;
    auto& a=s.patterns[0];a.port=1;a.channel=15;
    assert(a.step(0,60,true));assert(a.step(31*Beat16,72,true));
    assert(a.noteAt(0,60,240)>=0);
    assert(a.cell(0,64,240,480,true));assert(a.stepPitch(0,62));assert(a.noteAt(0,64,240)>=0&&a.noteAt(0,62,240)>=0);
    assert(a.noteAt(240,64,240)>=0);
    assert(a.cell(240,64,240,240,false));assert(a.cell(0,64,240,480,true));
    assert(s.add(false)==1);auto& b=s.patterns[1];b.port=0;b.channel=1;b.resize(4096*Bar);
    assert(b.cell(0,67,240,240,true));assert(b.cell(4095*Bar,70,120,240,true));b.resize(Bar);assert(b.notes.size()==1);
    assert(s.place(0,31,0));assert(s.place(1,1,0));assert(s.place(0,5,0));assert(!s.place(0,31,Bar));
    assert(s.clipAt(31,Bar)==0);assert(s.erase(31,Bar));assert(s.place(0,31,0));
    // Same exact pattern on separate routes; simultaneous sources.
    std::vector<Message> ev;auto emit=[&](Message m){ev.push_back(m);};
    StudioPlayer player;player.process({true,0,.1,0,0},s,0,true,0,emit);
    assert(ev.size()==5);
    assert(std::count_if(ev.begin(),ev.end(),[](auto m){return m.port==1&&m.status==0x9f&&m.data1==62;})==1);
    assert(std::count_if(ev.begin(),ev.end(),[](auto m){return m.port==0&&m.status==0x95&&m.data1==64;})==1);
    player.stop(emit);assert(ev.size()==10);ev.clear();
    player.process({true,7.75,.1,0,0},s,0,false,0,emit);assert(ev.size()==1&&ev[0].data1==72);
    player.stop(emit);ev.clear();
    s.patterns[0].chance=0;player.process({true,0,.1,0,0},s,0,false,0,emit);assert(ev.empty());s.patterns[0].chance=100;player.stop(emit);
    s.patterns[0].swing=50;player.process({true,7.75,.1,0,0},s,0,false,0,emit);assert(ev.empty());player.process({true,7.875,.1,0,0},s,0,false,0,emit);assert(ev.size()==1&&ev[0].data1==72);
    s.title="Song alpha";s.instruments[5]="Bass custom";
    int x=1;auto bytes=studioState(s,x);Studio q;assert(readStudio(q,x,bytes.data(),bytes.size()));assert(studioState(q,x)==bytes);assert(q.title==s.title&&q.routeName(5)=="Bass custom");
    assert(!readStudio(q,x,bytes.data(),bytes.size()-1));
    auto data=studioPatternFile(q.patterns[0],0,0,0);assert(data.find(R"("len":480,"1":64)")!=std::string::npos);
    for(int i=2;i<MaxPatterns;++i)assert(q.add(false)==i);
    assert(q.add(true)==-1);
    Studio all;
    for(int route=0;route<32;++route)assert(all.place(0,route,0));
    for(int route=0;route<32;++route)assert(all.clipAt(route,0)>=0);
}
