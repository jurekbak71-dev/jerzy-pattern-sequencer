#include "mpc_vst2_abi.h"
#include "studio_params.hpp"
#include "studio.hpp"
#include <cassert>
#include <chrono>
#include <dlfcn.h>
#include <thread>
#include <iostream>
using namespace jerzy;using namespace std::chrono_literals;
static VstTimeInfo t{};
static VstIntPtr host(AEffect*,VstInt32 op,VstInt32,VstIntPtr,void*,float){if(op==audioMasterVersion)return 2400;if(op==audioMasterGetTime)return reinterpret_cast<VstIntPtr>(&t);return 0;}
int main(int argc,char** argv){
 assert(argc==2);void* fake=dlopen("libasound.so.2",RTLD_NOW|RTLD_LOCAL);assert(fake);
 auto delivered=reinterpret_cast<int(*)(int,int,int)>(dlsym(fake,"delivered"));auto ports=reinterpret_cast<int(*)()>(dlsym(fake,"created_ports"));assert(delivered&&ports);
 auto lib=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);assert(lib);auto entry=reinterpret_cast<AEffect*(*)(audioMasterCallback)>(dlsym(lib,"VSTPluginMain"));assert(entry);auto* p=entry(host);
 auto set=[&](int i,float v){p->setParameter(p,i,v);};auto get=[&](int i){return p->getParameter(p,i);};
 auto push=[&](int i){set(i,1);assert(get(i)==0);};
 auto model=[&](){void* ptr=nullptr;auto n=p->dispatcher(p,effGetChunk,0,0,&ptr,0);assert(n>0);auto* b=static_cast<uint8_t*>(ptr);Studio s;int sel=0;bool found=false;
 // VST SDK wraps the extra state in its own chunk. Locate JFSC, exact 104-byte UI trailer.
 for(int i=0;i+108<n;++i)if(b[i]=='J'&&b[i+1]=='F'&&b[i+2]=='S'&&b[i+3]=='C'){
   for(int end=i+4;end+4<=n;++end)if(b[end]=='U'&&b[end+1]=='I'&&b[end+2]=='1'&&b[end+3]=='5'&&end-i>=100){if(readStudio(s,sel,b+i,end-i-100)){found=true;break;}}
   if(found)break;
 }assert(found);return s;};
 std::this_thread::sleep_for(40ms);assert(ports()==8);
 // Piano controls use exact same pattern routing as Rack.
 set(PianoPort,1);set(PianoChannel,1);assert(get(StepPort)==1&&get(StepChannel)==1&&get(PatternRoute)==1);
 push(PianoPress+56);assert(get(PianoCell+56)==1);
 push(PianoPress+56);assert(get(PianoCell+56)==1);push(DeleteNote);assert(get(PianoCell+56)==0);
 push(PianoPress+56);
 set(Duration,12.f/20);auto lenTest=model();assert(lenTest.patterns[0].notes[0].len==960);
 set(Grid,0);lenTest=model();assert(lenTest.patterns[0].notes[0].len==960&&lenTest.patterns[0].length==7680);
 set(Grid,2.f/7);set(Duration,6.f/20);push(RackPress+1);assert(get(PianoCell+57)==1);
 assert(get(RackZoom)==1&&get(PadEdit)==1&&get(PadMode)==0);
 // A real VST note-on event must toggle the selected rack row, not just select pitch.
 p->dispatcher(p,effSetSampleRate,0,0,nullptr,44100);p->dispatcher(p,effMainsChanged,0,1,nullptr,0);
 VstMidiEvent note{};note.type=kVstMidiType;note.byteSize=sizeof(note);note.midiData[0]=char(0x90);note.midiData[1]=39;note.midiData[2]=100;
 VstEvents events{};events.numEvents=1;events.events[0]=reinterpret_cast<VstEvent*>(&note);
 float pl[128]{},pr[128]{};float* po[]={pl,pr};
 auto pad=[&](){p->dispatcher(p,effProcessEvents,0,0,&events,0);p->processReplacing(p,nullptr,po,128);std::this_thread::sleep_for(35ms);};
 pad();assert(get(RackTouch+3)==1);pad();assert(get(RackTouch+3)==0);
 assert(int(std::lround(get(PadEvents)*1000000))==2&&int(std::lround(get(PadLast)*128))==39);

 set(StepLength,4.f/127); // five 1/16 steps = 1200 ticks
 push(MatchRoute);assert(get(TrackMidi)==1);
 push(SongPress);auto s=model();assert(s.clips.size()==1&&s.clips[0].start==0&&s.tracks[0].midi==127);
 // Off-grid with respect to the current Song snap (bar); append at exact end.
 set(SongGrid,0);push(AfterClip);s=model();assert(s.clips.size()==2&&s.clips[1].start==1200);
 push(AppendClip);s=model();assert(s.clips.size()==3&&s.clips[2].start==2400);
 push(DeleteClip);s=model();assert(s.clips.size()==2);
 // Select first clip with previous control; trim by a 1/16, then copy immediately.
 push(ClipPrev);push(ClipPrev);set(SongGrid,3.f/8); // 1/16
 push(TrimRight);s=model();assert(s.duration(s.clips[0])==960&&s.clips[1].start==1200);
 push(TrimLeft);s=model();assert(s.clips[0].start==240&&s.duration(s.clips[0])==720);
 // Move selected to row 2 at tick zero using touch mode, then copy to row 3.
 set(ClipTool,2.f/3);push(SongPress+16);s=model();assert(s.clips[0].route==1&&s.clips[0].start==0);
 set(ClipTool,1);push(SongPress+32);s=model();assert(s.clips.size()==3&&s.clips[2].route==2&&s.clips[2].start==0);
 // Route as high as H16 in pattern mode; playhead states and note-off.
 p->dispatcher(p,effSetSampleRate,0,0,nullptr,44100);p->dispatcher(p,effMainsChanged,0,1,nullptr,0);set(Enable,1);set(Mode,0);
 t.tempo=120;t.ppqPos=0;t.flags=kVstPpqPosValid|kVstTempoValid|kVstTransportPlaying;
 float l[128]{},r[128]{};float* out[]={l,r};
 p->processReplacing(p,nullptr,out,128);assert(get(StepLED)==1&&get(PianoLED)==1);assert(int(std::lround(get(PianoVisual+56)*31))&2);
 for(int j=1;j<100;++j){t.ppqPos=j*128*120./(60*44100);p->processReplacing(p,nullptr,out,128);std::this_thread::sleep_for(1ms);}
 assert(delivered(0,7,15)>0&&delivered(1,7,15)>0);
 t.flags&=~kVstTransportPlaying;p->processReplacing(p,nullptr,out,128);assert(get(StepLED)==0&&get(PianoLED)==0);
 // Route persistence and native port list. Also confirm test MIDI across all eight.
 for(int port=0;port<8;++port){set(PianoPort,port/7.f);push(TestNote);std::this_thread::sleep_for(12ms);assert(delivered(0,port,15)>0);}
 p->dispatcher(p,effClose,0,0,nullptr,0);dlclose(lib);dlclose(fake);std::cout<<"8 ALSA ports A-H, H16 note-on/off, touch Piano/Rack, Song exact append/trim/move/copy, playhead PASS\n";
}
