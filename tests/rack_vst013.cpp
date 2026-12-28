#include "mpc_vst2_abi.h"
#include "studio_params.hpp"
#include <cassert>
#include <cmath>
#include <chrono>
#include <dlfcn.h>
#include <thread>
#include <vector>
#include <filesystem>
#include <iostream>
using namespace jerzy;using namespace std::chrono_literals;
static VstTimeInfo t{};
static VstIntPtr host(AEffect*,VstInt32 op,VstInt32,VstIntPtr,void*,float){if(op==audioMasterVersion)return 2400;if(op==audioMasterGetTime)return reinterpret_cast<VstIntPtr>(&t);return 0;}
int main(int argc,char** argv){
 assert(argc==2);void* fake=dlopen("libasound.so.2",RTLD_NOW|RTLD_LOCAL);assert(fake);auto delivered=reinterpret_cast<int(*)(int,int,int)>(dlsym(fake,"delivered"));assert(delivered);
 auto lib=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);if(!lib)std::cerr<<dlerror();assert(lib);
 auto entry=reinterpret_cast<AEffect*(*)(audioMasterCallback)>(dlsym(lib,"VSTPluginMain"));assert(entry);auto* p=entry(host);assert(p->numParams==ParamCount&&p->numInputs==0&&(p->flags&effFlagsIsSynth));
 auto set=[&](int i,float v){p->setParameter(p,i,v);};auto get=[&](int i){return p->getParameter(p,i);};
 set(RackTouch,1);set(RackTouch+32,1);assert(get(RackTouch)==1&&get(RackTouch+32)==1);assert(get(PianoCell+56)==1&&get(PianoCell+48)==1);
 set(RackEdit,1);set(RackTouch,0);set(StepVel,16.f/126);assert(get(RackTouch)==1);assert(std::abs(get(PianoVel)-16.f/126)<.001f);
 set(RackTouch+32,0);assert(std::abs(get(PianoVel)-89.f/126)<.001f);
 set(PianoCell+41,1);assert(get(RackTouch+65)==1); // pitch38/time1 shared
 set(StepLength,4.f/127);assert(std::abs(get(LengthView)-4.f/(4096*48-1))<.00001f);
 set(SongCell,1);set(SongCell+8,1);set(SongCell+16,1);set(SongCell+24,1);assert(get(SongCell+24)==1);
 set(TrackFocus,1);set(TrackMidi,17.f/127); // fourth row B2
 void* ptr=nullptr;auto n=p->dispatcher(p,effGetChunk,0,0,&ptr,0);assert(n>0);std::vector<uint8_t> saved((uint8_t*)ptr,(uint8_t*)ptr+n);
 p->dispatcher(p,effClose,0,0,nullptr,0);p=entry(host);assert(p->dispatcher(p,effSetChunk,0,n,saved.data(),0)==1);assert(get(RackTouch)==1&&get(RackTouch+32)==1&&get(RackTouch+65)==1&&get(SongCell+24)==1);
 p->dispatcher(p,effSetSampleRate,0,0,nullptr,44100);p->dispatcher(p,effMainsChanged,0,1,nullptr,0);set(Enable,1);set(Mode,.5f);
 t.tempo=120;t.ppqPos=0;t.flags=kVstPpqPosValid|kVstTempoValid|kVstTransportPlaying;float l[128]{},r[128]{};float* out[]={l,r};
 std::this_thread::sleep_for(30ms);
 for(int j=0;j<110;++j){p->processReplacing(p,nullptr,out,128);std::this_thread::sleep_for(1ms);}
 assert(delivered(0,0,0)==3&&delivered(0,0,1)==3&&delivered(0,1,1)==3); // complete short rack on independent rows
 assert(delivered(1,1,1)==3);for(float v:l)assert(v==0); // MIDI-only audio is silent
 t.flags&=~kVstTransportPlaying;p->processReplacing(p,nullptr,out,128);
 set(PadEdit,1);set(PadMode,1);VstMidiEvent note{};note.type=kVstMidiType;note.byteSize=sizeof(note);note.midiData[0]=char(0x90);note.midiData[1]=43;note.midiData[2]=100;VstEvents events{};events.numEvents=1;events.events[0]=reinterpret_cast<VstEvent*>(&note);p->dispatcher(p,effProcessEvents,0,0,&events,0);p->processReplacing(p,nullptr,out,128);std::this_thread::sleep_for(25ms);assert(std::abs(get(RackBase)-40.f/124)<.001f&&get(RackRow)==1);
 set(SaveSong,1);std::this_thread::sleep_for(100ms);bool exists=false;auto root=std::filesystem::path(argv[1]).parent_path().parent_path().parent_path().parent_path()/"Jerzy Exports";for(auto& f:std::filesystem::directory_iterator(root))if(f.path().extension()==".mid")exists=true;assert(exists);
 p->dispatcher(p,effClose,0,0,nullptr,0);dlclose(lib);dlclose(fake);std::cout<<"Native VST instrument, rack, per-note velocity, piano, four song rows, ALSA routing, pads, state, Song export PASS\n";
}
