#include "rack.hpp"
#include "mpc_export.hpp"
#include <cassert>
#include <vector>
int main(){
    using namespace jerzy;
    RackProject p;
    auto& b=p[15];b.swing=50;
    for(int i=0;i<16;++i){auto& l=b.lanes[i];l.length=32;l.steps[0]=36+i;l.steps[31]=60+i;}
    b.lanes[15].port=1;
    auto state=rackState(p);RackProject q;
    assert(readRackState(q,state.data(),state.size()));assert(rackState(q)==state);
    state.back()=255;assert(!readRackState(q,state.data(),state.size()));assert(q[15].lanes[15].steps[31]==75);
    q[0]=q[15];q[0].lanes[15].steps[31]=77;assert(q[15].lanes[15].steps[31]==75);
    RackScheduler sched;std::vector<Message> ev;auto emit=[&](Message m){ev.push_back(m);};
    sched.process({true,0,.1,0,0},b,15,0,emit);assert(ev.size()==16);assert(ev.back().port==1&&ev.back().status==0x9f);
    sched.process({true,.1,.1,0,0},b,15,0,emit);assert(ev.size()==32);
    sched.stop(emit);ev.clear();
    b.lanes[15].solo=true;sched.process({true,0,.1,0,0},b,15,0,emit);assert(ev.size()==1&&ev[0].status==0x9f);
    b.lanes[15].mute=true;sched.process({true,.1,.1,0,0},b,15,0,emit);assert(ev.size()==2&&ev.back().status==0x8f);
    b.lanes[15].mute=false;b.lanes[15].chance=0;sched.stop(emit);ev.clear();
    sched.process({true,0,.1,0,0},b,15,0,emit);assert(ev.empty());
    b.lanes[15].chance=100;sched.stop(emit);
    sched.process({true,7.75,.10,0,0},b,15,0,emit);assert(ev.empty());
    sched.process({true,7.85,.15,0,0},b,15,0,emit);assert(ev.size()==1&&ev[0].data1==75);
    sched.stop(emit);
    ExportJob j;j.rack=true;j.rackLane=b.lanes[15];j.lane=15;j.bank=15;j.swing=50;j.bars=2;
    auto f=patternFile(j);assert(f.find("\"time\":7560,\"len\":120,\"1\":75")!=std::string::npos);
    j.rackLane.chance=0;assert(patternFile(j).empty());
}
