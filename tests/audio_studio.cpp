#include "studio_audio.hpp"
#include <cassert>
#include <filesystem>
int main(){
    using namespace jerzy;
    Studio s;auto& p=s.patterns[0];p.grid=5;p.resize(5*p.unit());assert(p.length==1600);p.step(0,60,true);p.step(p.unit(),60,true);p.setVelocity(127);assert(p.notes[1].vel==90);p.noteVelocity(1,127);assert(p.notes[1].vel==127);p.noteVelocity(0,127);p.swing=25;
    assert(s.place(0,0,0,8));assert(s.clipAt(0,Bar)>=0);
    SongClock clock;StudioPlayer player;std::vector<Message> ev;
    // 2 beat host cycle repeatedly wraps. Arrangement continues until 12,800 ticks.
    for(int k=0;k<8*20;++k){double pos=(k%40)*.05;auto b=clock.unwrap({true,pos,.05,0,2});player.process(b,s,0,true,0,[&](Message m){ev.push_back(m);});}
    assert(std::count_if(ev.begin(),ev.end(),[](auto m){return (m.status&0xf0)==0x90;})>=9);
    auto path=std::filesystem::temp_directory_path()/"jerzy-test-audio.wav";
    {std::ofstream f(path,std::ios::binary);auto n=[&](unsigned v,int bytes){for(int i=0;i<bytes;++i)f.put(char(v>>(8*i)));};f.write("RIFF",4);n(36+128,4);f.write("WAVEfmt ",8);n(16,4);n(1,2);n(1,2);n(48000,4);n(96000,4);n(2,2);n(16,2);f.write("data",4);n(128,4);for(int i=0;i<64;++i)n(16384,2);}
    Wav w;assert(loadWav(path,w));assert(w.rate==48000&&w.frames.size()==64&&w.frames[0][0]==.5f&&w.frames[0][1]==.5f);std::filesystem::remove(path);
    SampleBank bank{w};p.sample=w.name;p.source=1;p.pan=50;AudioPlayer audio;float l[32]{},r[32]{};
    audio.process({true,0,32./24000,0,0},s,0,false,0,bank,48000,l,r,32);
    assert(l[0]==.5f&&r[31]==.5f);audio.stop();
    p.source=2;s.tracks[0].audio=true;p.pan=0;std::fill(l,l+32,0);std::fill(r,r+32,0);audio.process({true,0,32./24000,0,0},s,0,true,0,bank,48000,l,r,32);
    assert(l[31]==.5f&&r[31]==0);audio.stop();
    int selection=0;auto state=studioState(s,0);Studio loaded;assert(readStudio(loaded,selection,state.data(),state.size()));assert(loaded.patterns[0].source==2&&loaded.patterns[0].grid==5&&loaded.clips[0].repeats==8&&loaded.patterns[0].sample==w.name);
}
