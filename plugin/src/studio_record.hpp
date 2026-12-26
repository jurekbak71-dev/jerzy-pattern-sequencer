#pragma once
#include "studio_audio.hpp"
#include <atomic>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <cerrno>
#include <ctime>

namespace jerzy {
// Single producer (audio thread), one consumer (background writer).
// No allocation, locks, syscalls or file IO in capture().
class SongRecorder {
public:
    enum Status {Idle,Preparing,Armed,Recording,Ready,Saving,Saved,Failed,SavedOnly,Limit};
    std::atomic<int> state{Idle};
    std::atomic<bool> stop{false};
    int row=0,start=0,rate=0;
    double ticks=0;
    size_t count=0;
    std::vector<std::array<float,2>> frames;
    bool arm(int track,size_t capacity){
        int old=state.load();
        if(old==Preparing||old==Armed||old==Recording||old==Ready||old==Saving)return false;
        if(!state.compare_exchange_strong(old,Preparing))return false;
        try{frames.resize(capacity);}catch(...){state=Failed;return false;}
        if(frames.empty()){state=Limit;return false;}
        row=track;start=rate=0;count=0;ticks=0;stop=false;
        state.store(Armed,std::memory_order_release);return true;
    }
    void requestStop(){stop=true;}
    void capture(bool playing,double pos,double blockTicks,int sampleRate,const float* l,const float* r,int n) noexcept{
        int st=state.load(std::memory_order_acquire);
        if(st!=Armed&&st!=Recording)return;
        if(stop||(!playing&&st==Recording)||(!playing&&st==Armed&&stop)){state.store(count?Ready:Idle,std::memory_order_release);return;}
        if(!playing||!l||!r||n<1||sampleRate<8000||!std::isfinite(pos)||pos<0||pos>=MaxBars*Bar||!std::isfinite(blockTicks)||blockTicks<=0)return;
        if(st==Armed){start=int(std::lround(pos));rate=sampleRate;state.store(Recording,std::memory_order_release);}
        if(sampleRate!=rate){state.store(count?Ready:Failed,std::memory_order_release);return;}
        size_t remain=frames.size()-count,add=std::min(remain,size_t(n));
        double tpf=blockTicks/n;add=std::min(add,size_t(std::max(0.,std::floor((MaxBars*Bar-start-ticks)/tpf))));
        for(size_t i=0;i<add;++i)frames[count+i]={std::isfinite(l[i])?std::clamp(l[i],-1.f,1.f):0.f,std::isfinite(r[i])?std::clamp(r[i],-1.f,1.f):0.f};
        count+=add;ticks+=add*tpf;
        if(add<size_t(n)||count==frames.size())state.store(count?Ready:Limit,std::memory_order_release);
    }
    bool take(Wav& w,int& track,int& at,int& length){
        int expect=Ready;if(!state.compare_exchange_strong(expect,Saving))return false;
        frames.resize(count);w.frames.swap(frames);w.rate=rate;track=row;at=start;length=std::max(1,int(std::ceil(ticks-1e-8)));return true;
    }
};
inline std::string saveRecording(const std::string& directory,const Wav& w){
    if(directory.empty()||w.frames.empty()||w.rate<8000||w.frames.size()>8*1024*1024)return {};
    if(mkdir(directory.c_str(),0755)!=0&&errno!=EEXIST)return {};
    int dir=open(directory.c_str(),O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);if(dir<0)return {};
    auto writeAll=[](int fd,const void* ptr,size_t n){auto p=static_cast<const unsigned char*>(ptr);while(n){ssize_t k=write(fd,p,n);if(k<0&&errno==EINTR)continue;if(k<=0)return false;p+=k;n-=size_t(k);}return true;};
    std::array<unsigned char,44> h{};auto four=[&](size_t o,const char* s){std::memcpy(h.data()+o,s,4);};
    auto le=[&](size_t o,uint32_t v,int n){for(int i=0;i<n;++i)h[o+i]=uint8_t(v>>(i*8));};
    uint32_t bytes=uint32_t(w.frames.size()*4);four(0,"RIFF");le(4,36+bytes,4);four(8,"WAVE");four(12,"fmt ");le(16,16,4);le(20,1,2);le(22,2,2);le(24,w.rate,4);le(28,w.rate*4,4);le(32,4,2);le(34,16,2);four(36,"data");le(40,bytes,4);
    for(int k=0;k<1000;++k){
        std::string name="Take-"+std::to_string(std::time(nullptr))+"-"+std::to_string(k)+".wav";
        int fd=openat(dir,name.c_str(),O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW|O_CLOEXEC,0644);
        if(fd<0){if(errno==EEXIST)continue;break;}
        bool ok=writeAll(fd,h.data(),h.size());std::array<uint8_t,4096> buf{};
        for(size_t i=0;ok&&i<w.frames.size();){size_t n=std::min(size_t(1024),w.frames.size()-i);
            for(size_t j=0;j<n;++j)for(int c=0;c<2;++c){int q=int(std::lround(std::clamp(w.frames[i+j][c],-1.f,1.f)*32767));uint16_t v=uint16_t(q);buf[j*4+c*2]=uint8_t(v);buf[j*4+c*2+1]=uint8_t(v>>8);}
            ok=writeAll(fd,buf.data(),n*4);i+=n;}
        ok=ok&&fsync(fd)==0;if(close(fd)!=0)ok=false;if(!ok)unlinkat(dir,name.c_str(),0);close(dir);return ok?directory+"/"+name:std::string{};
    }
    close(dir);return {};
}
}
