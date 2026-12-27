#include "studio.hpp"
#include "song_midi.hpp"
#include <cassert>
#include <iostream>
using namespace jerzy;
int main(){
 Studio s;s.patterns[0].port=7;s.patterns[0].channel=15;s.instruments[127]="Hype";s.patterns[0].resize(5*160);s.patterns[0].laneStep(0,40,true);s.tracks[0].midi=127;
 assert(s.place(0,0,0));assert(s.append(0,0,1)&&s.clips[1].start==800);
 assert(s.moveClipTo(1,1,333,true)&&s.clips.back().start==333);assert(!s.moveClipTo(1,0,100,true));
 auto b=studioState(s,0);Studio back;int id=0;assert(readStudio(back,id,b.data(),b.size())&&back.instruments[127]=="Hype"&&back.patterns[0].route()==127&&back.tracks[0].midi==127);
 auto midi=songMidi(back,120);assert(midi.find(std::string("\xff\x21\x01\x07",4))!=std::string::npos);
 Studio old;old.instruments[0]="Old label"; for(int k=32;k<Tracks;++k)old.tracks[k].midi=k%32;auto ob=studioState(old,0);ob[3]='B';
 // Old B stored only 32 aliases. Past title+32 length-prefixed alias strings remove 96 empty labels.
 size_t off=16;auto stringEnd=[&](){uint32_t n=0;for(int j=0;j<4;++j)n|=uint32_t(ob[off+j])<<(8*j);off+=4+n;};stringEnd();for(int i=0;i<32;++i)stringEnd();
 ob.erase(ob.begin()+off,ob.begin()+off+(MidiRoutes-32)*4);assert(readStudio(back,id,ob.data(),ob.size())&&back.instruments[0]=="Old label"&&back.instruments[127].empty());
 std::cout<<"128 MIDI routes, exact clip placement, state C and previous B migration, MIDI port 7 metadata PASS\n";
}
