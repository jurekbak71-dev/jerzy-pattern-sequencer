#include "studio.hpp"
#include <cassert>
#include <map>
#include <iostream>
using namespace jerzy;
int main(){
    Studio s;auto& a=s.patterns[0];a.resize(8*Beat16);a.step(0,60,true);a.step(Beat16,61,true);a.noteVelocity(0,42);a.setVelocity(120);assert(a.notes[0].vel==42&&a.notes[1].vel==90);a.step(2*Beat16,62,true);assert(a.notes[2].vel==120);
    assert(s.place(0,0,0));assert(s.append(0,0,1));assert(s.clips[1].start==8*Beat16&&s.end()==16*Beat16);
    assert(!s.resizePattern(0,9*Beat16));assert(s.resizePattern(0,8*Beat16));
    int p1=s.add(false),p2=s.add(false);auto& b=s.patterns[p1];b.resize(5*Beat16);b.step(0,65,true);auto& c=s.patterns[p2];c.grid=5;c.resize(7*c.unit());c.step(0,67,true);
    s.tracks[1].midi=17;s.tracks[2].midi=9;s.tracks[3].audio=true;s.tracks[3].name="Guitar";
    assert(s.place(p1,1,0,6));assert(s.place(p2,2,0,4));assert(s.end()==8960);
    SongClock clock;StudioPlayer player;std::map<int,int> counts;std::vector<std::pair<int,int>> ev;
    for(int k=0;k<2000;++k){auto blk=clock.unwrap({true,(k%100)*.01,.01,0,1});songSlices(blk,s,128,[&](SongSlice x){auto emit=[&](Message m){if((m.status&0xf0)==0x90){++counts[m.port*16+(m.status&15)];ev.push_back({m.data1,m.data2});}};player.process(x.block,s,0,true,0,emit);if(x.releaseAfter)player.stop(emit);});}
    assert(counts[0]==6&&counts[17]==6&&counts[9]==4);assert(ev[0].second==42||ev[1].second==42||ev[2].second==42);
    s.manual=true;s.songLength=2*Ticks;s.loop=true;s.loopStart=Ticks;s.loopEnd=2*Ticks;
    int seen=0; songSlices({true,1.99,.02,0,0},s,200,[&](SongSlice z){++seen;assert(z.block.playing);if(seen==1)assert(z.releaseAfter&&z.count==100);else assert(std::abs(z.block.position-1.)<1e-8);});assert(seen==2);
    s.loop=false;songSlices({true,1.99,.02,0,0},s,200,[&](SongSlice z){if(z.offset==100)assert(!z.block.playing);});
    s.tracks[1].solo=true;assert(s.audible(1)&&!s.audible(0));
    int id=0;auto state=studioState(s,id);Studio q;assert(readStudio(q,id,state.data(),state.size()));assert(q.tracks[1].midi==17&&q.tracks[3].audio&&q.tracks[3].name=="Guitar"&&q.manual&&q.songLength==1920&&q.loopStart==960&&q.tracks[1].solo);
    std::cout<<"8-step append; 5/7 independent cycles; fixed MIDI routes; note velocity; Song endpoint/loop/state: PASS\n";
}
