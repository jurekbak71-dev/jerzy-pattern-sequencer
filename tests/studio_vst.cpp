#include "mpc_vst2_abi.h"
#include "studio_params.hpp"
#include <cassert>
#include <cmath>
#include <chrono>
#include <dlfcn.h>
#include <thread>
#include <vector>
#include <filesystem>
#include <fstream>
#include <iterator>
using namespace jerzy;
using namespace std::chrono_literals;
static VstTimeInfo t{};
static VstIntPtr host(AEffect*,VstInt32 op,VstInt32,VstIntPtr,void*,float){
    if(op==audioMasterVersion)return 2400;
    if(op==audioMasterGetTime)return reinterpret_cast<VstIntPtr>(&t);
    return 0;
}
int main(int argc,char** argv){
    assert(argc==2);void* fake=dlopen("libasound.so.2",RTLD_NOW|RTLD_LOCAL);assert(fake);
    auto delivered=reinterpret_cast<int(*)(int,int,int)>(dlsym(fake,"delivered"));assert(delivered);
    auto lib=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);assert(lib);
    auto entry=reinterpret_cast<AEffect*(*)(audioMasterCallback)>(dlsym(lib,"VSTPluginMain"));assert(entry);
    auto* p=entry(host);assert(p->numParams==ParamCount);
    auto set=[&](int i,float v){p->setParameter(p,i,v);};
    auto get=[&](int i){return p->getParameter(p,i);};
    // A read-only waveform parameter must not be interpreted as a touch command.
    for(int i=WaveBase;i<DefaultVel;++i)set(i,1);
    // Pattern 1: a step event immediately appears in the horizontal piano.
    set(StepPort,1);set(StepChannel,1);set(StepPitch,60.f/127);set(StepOn,1);set(StepPitch+31,72.f/127);set(StepOn+31,1);
    // C4 is lower row, octave default 5 (MIDI C4).
    assert(get(PianoCell+88)==1);
    set(FocusStep,0);set(StepVel,41.f/126);assert(std::abs(get(StepVelBase)-42.f/127)<.001f);
    assert(std::abs(get(StepVelBase+31)-90.f/127)<.001f);
    set(DefaultVel,119.f/126);assert(std::abs(get(StepVelBase+31)-90.f/127)<.001f);
    set(StepLength,32.f/127);assert(std::abs(get(StepLength)-32.f/127)<.001f);set(StepLength,31.f/127);
    set(DefaultVel,89.f/126);
    set(AdjustBase+1,1);assert(get(StepSelect)==0); // nonexistent pattern rejected safely
    set(AdjustBase+1,1);assert(get(StepSelect)==0);
    set(Duration,1.f/15);set(PianoCell+56,1); // E4 pitch 64, two cells
    assert(get(PianoCell+57)==1&&get(StepOn)==1);
    // Add pattern through Piano, select the exact same ID in Step.
    set(PianoAdd,1);assert(get(StepOn)==0&&get(StepSelect)>0);
    set(PianoChannel,1.f/15);set(PianoCell+32,1); // G4
    set(StepSelect,0);assert(get(StepOn)==1&&get(StepOn+31)==1&&get(StepPort)==1);
    assert(get(PianoSelect)==0&&get(PianoCell+56)==1);
    // All rows route independently; mixing edits from both views.
    set(SongSelect,1.f/127);set(SongCell+8,1);assert(get(SongCell+8)==1);
    set(SongSelect,0);set(SongCell+16,1);assert(get(SongCell+16)==1); // default B:16, actual A:3
    set(SongPort,.75f);set(SongCell+56,1);assert(get(SongCell+56)==1);
    set(NameRoute,1);set(NameAlias,6.f/23);
    void* bytes=nullptr;auto size=p->dispatcher(p,effGetChunk,0,0,&bytes,0);assert(size>0&&bytes);
    auto* start=static_cast<uint8_t*>(bytes);std::vector<uint8_t> chunk(start,start+size);
    p->dispatcher(p,effClose,0,0,nullptr,0);
    p=entry(host);assert(p->dispatcher(p,effSetChunk,0,size,chunk.data(),0)==1);
    assert(get(StepOn+31)==1&&get(PianoCell+56)==1&&get(SongCell+56)==1);
    p->dispatcher(p,effSetSampleRate,0,0,nullptr,44100);
    p->dispatcher(p,effMainsChanged,0,1,nullptr,0);
    // Test MIDI note works with transport stopped, independently of Enable.
    set(TestNote,1);
    auto until=std::chrono::steady_clock::now()+1s;
    while(delivered(0,1,15)<1&&std::chrono::steady_clock::now()<until)std::this_thread::sleep_for(1ms);
    assert(delivered(0,1,15)==1);
    until=std::chrono::steady_clock::now()+1s;
    while(delivered(1,1,15)<1&&std::chrono::steady_clock::now()<until)std::this_thread::sleep_for(1ms);
    assert(delivered(1,1,15)==1);
    set(Enable,1);set(Mode,.5f);
    t.tempo=120;t.ppqPos=0;t.flags=kVstPpqPosValid|kVstTempoValid|kVstTransportPlaying;
    float l[128]{},r[128]{};float* audio[]={l,r};
    until=std::chrono::steady_clock::now()+1s;
    while((delivered(0,1,15)<3||delivered(0,0,1)<1||delivered(0,0,2)<2)&&std::chrono::steady_clock::now()<until){
        p->processReplacing(p,nullptr,audio,128);std::this_thread::sleep_for(1ms);
    }
    assert(delivered(0,1,15)==3&&delivered(0,0,1)==1&&delivered(0,0,2)==2);
    assert(get(SongLED)==1);
    t.flags&=~kVstTransportPlaying;p->processReplacing(p,nullptr,audio,128);
    until=std::chrono::steady_clock::now()+1s;
    while(delivered(1,0,2)<2&&std::chrono::steady_clock::now()<until)std::this_thread::sleep_for(1ms);
    assert(delivered(1,0,2)==2);
    // Hardware-pad equivalent incoming VST note (bank 17-32).
    set(PadEdit,1);set(PadBank,1);
    VstMidiEvent note{};note.type=kVstMidiType;note.byteSize=sizeof(note);note.midiData[0]=char(0x90);note.midiData[1]=36;note.midiData[2]=100;
    VstEvents events{};events.numEvents=1;events.events[0]=reinterpret_cast<VstEvent*>(&note);
    p->dispatcher(p,effProcessEvents,0,0,&events,0);p->processReplacing(p,nullptr,audio,128);
    until=std::chrono::steady_clock::now()+1s;while(get(StepOn+16)==0&&std::chrono::steady_clock::now()<until)std::this_thread::sleep_for(1ms);
    assert(get(StepOn+16)==1);
    set(ExportSelect,0);set(Save,1);
    auto root=std::filesystem::path(argv[1]).parent_path().parent_path().parent_path().parent_path()/"Jerzy Exports";
    until=std::chrono::steady_clock::now()+2s;std::string data;
    while(std::chrono::steady_clock::now()<until){
        if(std::filesystem::exists(root))for(auto& f:std::filesystem::directory_iterator(root)){std::ifstream in(f.path());data.assign(std::istreambuf_iterator<char>(in),{});}
        if(data.find("]}}")!=std::string::npos)break;
        std::this_thread::sleep_for(10ms);
    }
    assert(data.find(R"("len":480,"1":64)")!=std::string::npos);
    p->dispatcher(p,effClose,0,0,nullptr,0);dlclose(lib);dlclose(fake);
}
