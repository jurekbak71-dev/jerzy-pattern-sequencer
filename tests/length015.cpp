#include "studio.hpp"
#include <cassert>
#include <iostream>
using namespace jerzy;
int main(){
 Studio s;auto& p=s.patterns[0];p.resize(Bar*4);
 assert(NoteTicks[nearestDuration(240)-1]==240);
 assert(p.cell(0,60,p.unit(),NoteTicks[12],true));
 assert(p.notes[0].len==960);
 p.grid=0;assert(p.notes[0].len==960&&p.length==Bar*4);
 p.grid=3;assert(p.noteLength(0,480)&&p.notes[0].len==480);
 assert(p.laneStep(240,60,true,240));assert(p.notes.size()==2&&p.notes[0].len==240&&p.notes[1].len==240);
 assert(p.noteLength(0,960)&&p.notes[0].len==240);
 assert(p.laneStep(240,60,false,240)&&p.notes.size()==1);
 assert(padStep(36,36,0,16)==0&&padStep(51,36,0,16)==15&&padStep(52,36,0,16)==-1);
 assert(padStep(36,36,1,32)==16&&padStep(51,36,1,32)==31);
 assert(padStep(36,36,1,16)==-1&&padStep(30,36,0,16)==-1);
 std::cout<<"Absolute note durations, grid independence, safe retrigger, pad map PASS\n";
}
