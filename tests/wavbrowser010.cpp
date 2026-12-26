#include "mpc_vst2_abi.h"
#include "studio_params.hpp"
#include <cassert>
#include <chrono>
#include <dlfcn.h>
#include <thread>
#include <string>
#include <filesystem>
#include <fstream>
#include <cmath>
#include <iostream>
using namespace jerzy;using namespace std::chrono_literals;
static VstTimeInfo t{};
static VstIntPtr host(AEffect*,VstInt32 op,VstInt32,VstIntPtr,void*,float){if(op==audioMasterVersion)return 2400;if(op==audioMasterGetTime)return reinterpret_cast<VstIntPtr>(&t);return 0;}
int main(int argc,char** argv){
    assert(argc==2);auto root=std::filesystem::path(argv[1]).parent_path().parent_path().parent_path().parent_path();
    std::filesystem::create_directories(root/"WAV-Test");
    auto path=root/"WAV-Test"/"fixture.wav";
    {std::ofstream f(path,std::ios::binary);auto n=[&](unsigned v,int bytes){for(int i=0;i<bytes;++i)f.put(char(v>>(8*i)));};f.write("RIFF",4);n(36+4096,4);f.write("WAVEfmt ",8);n(16,4);n(1,2);n(1,2);n(44100,4);n(88200,4);n(2,2);n(16,2);f.write("data",4);n(4096,4);for(int i=0;i<2048;++i)n(16384,2);}
    auto lib=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);assert(lib);auto entry=reinterpret_cast<AEffect*(*)(audioMasterCallback)>(dlsym(lib,"VSTPluginMain"));assert(entry);AEffect* p=entry(host);
    auto set=[&](int i,float v){p->setParameter(p,i,v);};auto get=[&](int i){return p->getParameter(p,i);};
    auto display=[&](int i){char b[128]{};p->dispatcher(p,effGetParamDisplay,i,0,b,0);return std::string(b);};
    auto select=[&](const std::string& n){for(int i=0;i<32;++i){set(BrowserEntry,i/31.f);if(display(BrowserEntry)==n)return true;}return false;};
    auto until=std::chrono::steady_clock::now()+2s;while(!select("WAV-Test")&&std::chrono::steady_clock::now()<until)std::this_thread::sleep_for(20ms);assert(select("WAV-Test"));
    set(BrowserOpen,1);until=std::chrono::steady_clock::now()+2s;while(!select("fixture.wav")&&std::chrono::steady_clock::now()<until)std::this_thread::sleep_for(20ms);assert(select("fixture.wav"));
    set(BrowserPreview,1);std::this_thread::sleep_for(100ms);
    p->dispatcher(p,effSetSampleRate,0,0,nullptr,44100);p->dispatcher(p,effMainsChanged,0,1,nullptr,0);
    t.tempo=120;t.ppqPos=0;t.flags=kVstPpqPosValid|kVstTempoValid;
    float l[128]{},r[128]{};float* stereo[]={l,r};p->processReplacing(p,nullptr,stereo,128);assert(l[0]>.3f&&r[0]>.3f);
    // Direct linear import is independent of the selected MIDI pattern.
    set(BrowserUse,1);until=std::chrono::steady_clock::now()+2s;while(display(SongWav)!="fixture.wav"&&std::chrono::steady_clock::now()<until)std::this_thread::sleep_for(20ms);
    assert(display(SongWav)=="fixture.wav"&&get(Source)==0);
    for(int k=0;k<32;++k)p->processReplacing(p,nullptr,stereo,128);
    set(SongPort,1);set(SongCell,1);assert(get(SongCell)==1&&get(Source)==0);
    set(Enable,1);set(Mode,.5f);t.flags|=kVstTransportPlaying;
    p->processReplacing(p,nullptr,stereo,128);assert(l[0]>.4f&&r[0]>.4f);
    t.flags&=~kVstTransportPlaying;p->processReplacing(p,nullptr,stereo,128);set(Mode,0);
    set(BrowserLoad,1);until=std::chrono::steady_clock::now()+2s;while(get(Source)<.49f&&std::chrono::steady_clock::now()<until)std::this_thread::sleep_for(20ms);assert(get(Source)==.5f&&display(SampleFile)=="fixture.wav");
    // wait for audition to finish and program sampler independently
    for(int k=0;k<32;++k)p->processReplacing(p,nullptr,stereo,128);
    set(StepOn,1);set(Enable,1);t.flags|=kVstTransportPlaying;
    p->processReplacing(p,nullptr,stereo,128);assert(l[0]>.1f&&r[0]>.1f);
    p->dispatcher(p,effClose,0,0,nullptr,0);dlclose(lib);
    std::filesystem::remove_all(root/"WAV-Test");
    std::cout<<"WAV Browser directory open, real preview, load -> sampler stereo render: PASS\n";
}
