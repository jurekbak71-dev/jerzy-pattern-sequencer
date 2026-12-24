#include "studio.hpp"
#include "studio_export.hpp"
#include <cassert>
#include <vector>
int main(){
    using namespace jerzy;Studio s;
    auto& a=s.patterns[0];a.port=1;a.channel=15;a.active[0]=true;a.pitch[0]=60;a.active[31]=true;a.pitch[31]=72;a.rebuild();
    auto& b=s.patterns[1];b.port=0;b.channel=1;b.resize(4096*Bar);
    assert(b.cell(0,64,240,480,true));assert(b.cell(0,67,240,240,true));assert(b.cell(4095*Bar,70,120,240,true));
    assert(b.noteAt(240,64,240)>=0&&b.noteAt(240,67,240)<0);
    assert(b.cell(240,64,240,240,false));assert(b.cell(0,64,240,480,true));
    b.resize(Bar);assert(b.notes.size()==2);
    assert(s.place(0,31,0));assert(s.place(1,1,0));assert(!s.place(0,1,0));assert(!s.place(0,31,Bar));
    assert(s.clipAt(31,Bar)==0);assert(s.erase(31,Bar));assert(s.place(0,31,0));
    std::vector<Message> ev;auto emit=[&](Message m){ev.push_back(m);};
    StudioPlayer player;player.process({true,0,.1,0,0},s,0,true,0,emit);
    assert(ev.size()==3);assert(std::count_if(ev.begin(),ev.end(),[](auto m){return m.port==1&&m.status==0x9f&&m.data1==60;})==1);
    player.process({true,.1,.1,0,0},s,0,true,0,emit);assert(ev.size()==4);
    player.stop(emit);assert(ev.size()==6);ev.clear();
    player.process({true,7.75,.1,0,0},s,0,false,0,emit);assert(ev.size()==1&&ev[0].data1==72);
    player.stop(emit);ev.clear();
    a.chance=0;player.process({true,0,.1,0,0},s,0,false,0,emit);assert(ev.empty());a.chance=100;player.stop(emit);
    a.swing=50;a.rebuild();assert(a.notes[1].start==31*240+120);
    int x=0,y=1;auto bytes=studioState(s,x,y);Studio q;assert(readStudio(q,x,y,bytes.data(),bytes.size()));assert(studioState(q,x,y)==bytes);
    assert(!readStudio(q,x,y,bytes.data(),bytes.size()-1));
    auto data=studioPatternFile(q.patterns[1],1,0,0);assert(data.find("\"len\":480,\"1\":64")!=std::string::npos);
    for(int i=2;i<MaxPatterns;++i)assert(q.add(false)==i);
    assert(q.add(true)==-1);
}
