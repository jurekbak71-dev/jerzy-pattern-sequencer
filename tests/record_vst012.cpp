#include "mpc_vst2_abi.h"
#include "studio_params.hpp"
#include <algorithm>
#include <cassert>
#include <chrono>
#include <thread>
#include <dlfcn.h>
#include <filesystem>
#include <iostream>
#include <string>
using namespace jerzy;using namespace std::chrono_literals;
static VstTimeInfo t{};
static VstIntPtr host(AEffect*,VstInt32 op,VstInt32,VstIntPtr,void*,float){if(op==audioMasterVersion)return 2400;if(op==audioMasterGetTime)return reinterpret_cast<VstIntPtr>(&t);return 0;}
int main(int argc,char** argv){
    assert(argc==2);auto lib=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);assert(lib);
    auto entry=reinterpret_cast<AEffect*(*)(audioMasterCallback)>(dlsym(lib,"VSTPluginMain"));assert(entry);AEffect* p=entry(host);
    assert(p->numInputs==2&&p->numOutputs==2&&!(p->flags&effFlagsIsSynth));
    auto set=[&](int i,float v){p->setParameter(p,i,v);};
    auto display=[&](int i){char b[128]{};p->dispatcher(p,effGetParamDisplay,i,0,b,0);return std::string(b);};
    auto root=std::filesystem::path(argv[1]).parent_path().parent_path().parent_path().parent_path()/"Jerzy Recordings";
    p->dispatcher(p,effSetSampleRate,0,0,nullptr,44100);p->dispatcher(p,effMainsChanged,0,1,nullptr,0);
    t.tempo=120;t.ppqPos=0;t.flags=kVstPpqPosValid|kVstTempoValid;
    float l[128],r[128];float* in[]={l,r};
    std::fill_n(l,128,.25f);std::fill_n(r,128,-.5f);
    p->processReplacing(p,in,in,128);assert(l[0]==.25f&&r[0]==-.5f);
    set(InputMonitor,0);set(SongPort,1);set(TrackFocus,0);set(RecArm,1);
    auto until=std::chrono::steady_clock::now()+3s;while(display(RecState)!="Armed / PLAY"&&std::chrono::steady_clock::now()<until)std::this_thread::sleep_for(10ms);assert(display(RecState)=="Armed / PLAY");
    t.flags|=kVstTransportPlaying;
    for(int k=0;k<10;++k){std::fill_n(l,128,.25f);std::fill_n(r,128,-.5f);t.ppqPos=k*128.*120/(60*44100);p->processReplacing(p,in,in,128);assert(l[0]==0&&r[0]==0);}
    t.flags&=~kVstTransportPlaying;p->processReplacing(p,in,in,128);
    until=std::chrono::steady_clock::now()+3s;while(display(RecState)!="Saved to Song"&&std::chrono::steady_clock::now()<until)std::this_thread::sleep_for(10ms);assert(display(RecState)=="Saved to Song"&&p->getParameter(p,SongCell)==1);
    assert(std::filesystem::exists(root)&&std::filesystem::directory_iterator(root)!=std::filesystem::directory_iterator{});
    t.flags|=kVstTransportPlaying;t.ppqPos=0;std::fill_n(l,128,0);std::fill_n(r,128,0);
    p->processReplacing(p,in,in,128);assert(l[0]>.24f&&r[0]<-.49f);
    t.flags&=~kVstTransportPlaying;p->processReplacing(p,in,in,128);
    p->dispatcher(p,effClose,0,0,nullptr,0);dlclose(lib);std::filesystem::remove_all(root);
    std::cout<<"VST2 stereo input, in-place monitor, record, WAV disk file, Song clip and replay: PASS\n";
}
