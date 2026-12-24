#include "mpc_vst2_abi.h"
#include "studio_params.hpp"
#include <cassert>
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
    // Program step 32, distinct routing, new empty pattern, select original.
    set(StepPort,1);set(StepChannel,1);set(StepPitch,60.f/127);set(StepOn,1);set(StepPitch+31,72.f/127);set(StepOn+31,1);
    set(StepAdd,1);assert(get(StepOn)==0&&get(StepSelect)>0);
    set(StepSelect,0);assert(get(StepOn)==1&&get(StepOn+31)==1&&get(StepPort)==1);
    // Piano polyphony, lengths, different route and a second time page.
    set(PianoChannel,1.f/15);set(PianoBars,1.f/4095);set(Duration,1.f/15);
    set(PianoCell+4,1);set(PianoCell+7,1);
    assert(get(PianoCell+16)==1); // held note projected into next row
    set(PianoPage,1.f/16383);assert(get(PianoCell+4)==0);
    set(PianoCell+5,1);set(PianoPage,0);assert(get(PianoCell+4)==1);
    // Playlist uses the shared pattern IDs. Route A:2 and B:16.
    set(SongSelect,1.f/127);set(SongCell+8,1);assert(get(SongCell+8)==1);
    set(SongSelect,0);set(SongPort,1);set(SongGroup,1);set(SongCell+56,1);assert(get(SongCell+56)==1);
    set(SongCell,1);assert(get(SongCell)==0); // wrong route rejected
    void* bytes=nullptr;auto size=p->dispatcher(p,effGetChunk,0,0,&bytes,0);assert(size>0&&bytes);
    auto* start=static_cast<uint8_t*>(bytes);std::vector<uint8_t> chunk(start,start+size);
    p->dispatcher(p,effClose,0,0,nullptr,0);
    p=entry(host);assert(p->dispatcher(p,effSetChunk,0,size,chunk.data(),0)==1);
    assert(get(StepOn+31)==1&&get(PianoCell+4)==1&&get(SongCell+56)==1);
    p->dispatcher(p,effSetSampleRate,0,0,nullptr,44100);
    p->dispatcher(p,effMainsChanged,0,1,nullptr,0);
    set(Enable,1);set(Mode,.5f);
    t.tempo=120;t.ppqPos=0;t.flags=kVstPpqPosValid|kVstTempoValid|kVstTransportPlaying;
    float l[128]{},r[128]{};float* audio[]={l,r};
    auto until=std::chrono::steady_clock::now()+1s;
    while((delivered(0,1,15)<1||delivered(0,0,1)<2)&&std::chrono::steady_clock::now()<until){p->processReplacing(p,nullptr,audio,128);std::this_thread::sleep_for(1ms);}
    assert(delivered(0,1,15)==1&&delivered(0,0,1)==2);
    t.flags&=~kVstTransportPlaying;p->processReplacing(p,nullptr,audio,128);
    until=std::chrono::steady_clock::now()+1s;while(delivered(1,0,1)<2&&std::chrono::steady_clock::now()<until)std::this_thread::sleep_for(1ms);
    assert(delivered(1,0,1)==2&&delivered(1,1,15)==1);
    // Export selected piano pattern.
    set(ExportSelect,1.f/127);set(Save,1);
    auto root=std::filesystem::path(argv[1]).parent_path().parent_path().parent_path().parent_path()/"Jerzy Exports";
    until=std::chrono::steady_clock::now()+2s;std::string data;
    while(std::chrono::steady_clock::now()<until){
        if(std::filesystem::exists(root))for(auto& f:std::filesystem::directory_iterator(root)){std::ifstream in(f.path());data.assign(std::istreambuf_iterator<char>(in),{});}
        if(data.find("]}}")!=std::string::npos)break;
        std::this_thread::sleep_for(10ms);
    }
    assert(data.find("\"len\":480,\"1\":64")!=std::string::npos);
    p->dispatcher(p,effClose,0,0,nullptr,0);dlclose(lib);dlclose(fake);
}
