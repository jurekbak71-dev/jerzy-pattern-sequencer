#include "studio.hpp"
#include "song_midi.hpp"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace jerzy;
int main(){
 Studio s;auto& p=s.patterns[0];p.resize(5*240);
 assert(p.laneStep(0,36,true)&&p.laneStep(0,38,true));assert(p.notes.size()==2);
 assert(p.noteVelocity(p.onset(0,36),17));assert(p.notes[p.onset(0,38)].vel==90);
 assert(p.laneStep(0,36,false));assert(p.onset(0,38)>=0);assert(p.laneStep(0,36,true));
 assert(p.noteAt(0,36,240)>=0);assert(p.cell(240,40,240,240,true));assert(p.onset(240,40)>=0);
 int id=s.add(false);s.patterns[id].grid=6;s.patterns[id].resize(7*160);s.patterns[id].laneStep(0,48,true);
 assert(s.place(0,0,0,7));assert(s.place(1,1,0,8));s.tracks[1].midi=17;
 auto data=songMidi(s,120);assert(data.substr(0,4)=="MThd");assert((unsigned char)data[11]==3);
 auto state=studioState(s,0);Studio back;int sel=0;assert(readStudio(back,sel,state.data(),state.size()));assert(songMidi(back,120)==data);
 std::ofstream("/tmp/fl013-test.mid",std::ios::binary).write(data.data(),data.size());
 s.manual=true;s.songLength=400;auto shortSong=songMidi(s,120);assert(shortSong!=data);
 s.tracks[0].mute=true;s.tracks[1].mute=true;assert(songMidi(s,120).empty());
 std::cout<<"Rack lanes, individual velocity, shared piano, polymeter, state, export PASS\n";
}
