#include "studio_audio.hpp"
#include <cassert>
#include <iostream>
using namespace jerzy;
int main(){
    Studio s;auto& p=s.patterns[0];p.resize(8*Beat16);p.step(0,60,true);
    s.tracks[1].audio=true;
    assert(s.place(0,0,0));assert(s.placeAudio("test.wav",1,0,960));
    assert(s.patterns.size()==1&&s.clips[1].audio()&&s.end()==1920);
    assert(s.duplicateClip(1)&&s.clips[2].start==960);
    assert(!s.moveClip(2,959));assert(s.moveClip(2,1200));
    assert(s.trimClip(2,240,-240));assert(s.clips[2].offset==240&&s.duration(s.clips[2])==480);
    assert(s.splitClip(2,1680)&&s.duration(s.clips[2])==240&&s.clips[3].offset==480);
    assert(s.trimClip(3,0,240)&&s.end()==2160);
    assert(s.splitClip(0,480)&&s.clips.back().offset==480);
    assert(s.resizePattern(0,960)&&s.duration(s.clips[0])==480);
    auto bytes=studioState(s,0);Studio back;int id=0;assert(readStudio(back,id,bytes.data(),bytes.size()));
    assert(back.clips[1].sample=="test.wav"&&back.clips[1].audio()&&back.clips[3].offset==480&&back.end()==2160);
    Wav w;w.name="test.wav";w.rate=8000;w.frames.resize(8000,{.25f,.5f});SampleBank bank{w};AudioPlayer ap;StudioPlayer mp;
    float l[80]{},r[80]{};int notes=0;Block b{true,0,.01,0,0};
    ap.process(b,back,0,true,0,bank,8000,l,r,80);
    mp.process(b,back,0,true,0,[&](Message m){if((m.status&0xf0)==0x90)++notes;});
    assert(l[0]==.25f&&r[0]==.5f&&notes==1);
    back.tracks[1].mute=true;ap.stop();std::fill(l,l+80,0);std::fill(r,r+80,0);ap.process(b,back,0,true,0,bank,8000,l,r,80);assert(l[0]==0&&r[0]==0);
    std::cout<<"Independent WAV clip / MIDI overlap / exact trim, split, move, duplicate / state and stereo output: PASS\n";
}
