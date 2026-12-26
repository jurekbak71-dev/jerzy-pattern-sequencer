#pragma once
#include "studio.hpp"
#include <fstream>
#include <filesystem>
#include <cstring>
namespace jerzy {
struct Wav {
    std::string name;
    int rate=0;
    std::vector<std::array<float,2>> frames;
};
inline bool loadWav(const std::filesystem::path& path,Wav& w,size_t limit=8*1024*1024){
    std::ifstream f(path,std::ios::binary);uint8_t h[12]{};
    auto u16=[](const uint8_t* p){return unsigned(p[0])|(unsigned(p[1])<<8);};
    auto u32=[](const uint8_t* p){return uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);};
    if(!f.read(reinterpret_cast<char*>(h),12)||std::memcmp(h,"RIFF",4)||std::memcmp(h+8,"WAVE",4))return false;
    unsigned format=0,ch=0,rate=0,bits=0,align=0;std::streampos data=-1;unsigned bytes=0;
    for(int i=0;i<256&&f.read(reinterpret_cast<char*>(h),8);++i){
        unsigned n=u32(h+4);auto start=f.tellg();
        if(!std::memcmp(h,"fmt ",4)&&n>=16){uint8_t fmt[16];if(!f.read(reinterpret_cast<char*>(fmt),16))return false;
            format=u16(fmt);ch=u16(fmt+2);rate=u32(fmt+4);align=u16(fmt+12);bits=u16(fmt+14);}
        if(!std::memcmp(h,"data",4)){data=start;bytes=n;}
        if(data>=0&&format)break;
        f.seekg(start+std::streamoff(n)+std::streamoff(n%2));
    }
    if(data<0||ch<1||ch>2||rate<8000||rate>192000||(format!=1&&format!=3)||(format==1&&bits!=16&&bits!=24&&bits!=32)||(format==3&&bits!=32)||align!=ch*(bits/8)||bytes/align>limit||bytes%align||!bytes)return false;
    f.clear();f.seekg(data);Wav result;result.name=path.filename().string();result.rate=int(rate);result.frames.resize(bytes/align);
    for(auto& frame:result.frames){uint8_t b[8];if(!f.read(reinterpret_cast<char*>(b),align))return false;
        for(unsigned c=0;c<ch;++c){auto p=b+c*(bits/8);float x=0;
            if(format==3){uint32_t u=u32(p);std::memcpy(&x,&u,4);if(!std::isfinite(x))x=0;}
            else if(bits==16)x=float(int16_t(u16(p)))/32768.f;
            else if(bits==24){int32_t k=int32_t(uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16));if(k&0x800000)k-=0x1000000;x=float(k)/8388608.f;}
            else x=float(int32_t(u32(p)))/2147483648.f;
            frame[c]=std::clamp(x,-1.f,1.f);
        }if(ch==1)frame[1]=frame[0];
    }w=std::move(result);return true;
}
using SampleBank=std::vector<Wav>;
inline int findWav(const SampleBank& bank,const std::string& n){for(size_t i=0;i<bank.size();++i)if(bank[i].name==n)return int(i);return -1;}
class WavPreview {
    int file_=-1;double pos_=0;
public:
    void start(int f){file_=f;pos_=0;}
    void stop(){file_=-1;}
    void process(const SampleBank& bank,double sr,float* l,float* r,int n){if(file_<0||file_>=int(bank.size())||sr<=0||!l||!r)return;const auto& w=bank[file_];for(int i=0;i<n;++i){if(pos_>=w.frames.size()){stop();break;}const auto& f=w.frames[size_t(pos_)];l[i]=std::clamp(l[i]+f[0]*.7f,-1.f,1.f);r[i]=std::clamp(r[i]+f[1]*.7f,-1.f,1.f);pos_+=w.rate/sr;}}
};
class AudioPlayer {
    struct Voice {int file=-1;double pos=0,step=0,end=0;float l=0,r=0;};
    std::array<Voice,64> voices_{};
    TransportWindow clock_;
    static double first(const Wav& w,const StudioPattern& p){return double(w.frames.size())*p.trimStart/100;}
    static double last(const Wav& w,const StudioPattern& p){return double(w.frames.size())*p.trimEnd/100;}
    static float left(const StudioPattern& p){return p.gain*.01f*std::min(1.f,(100-p.pan)/50.f);}
    static float right(const StudioPattern& p){return p.gain*.01f*std::min(1.f,p.pan/50.f);}
    static void mix(const Wav& w,double pos,float gainL,float gainR,float* l,float* r,int i){
        if(pos<0||pos>=w.frames.size())return;
        size_t a=size_t(pos),b=std::min(a+1,w.frames.size()-1);float f=float(pos-a);
        l[i]+=(w.frames[a][0]+(w.frames[b][0]-w.frames[a][0])*f)*gainL;
        r[i]+=(w.frames[a][1]+(w.frames[b][1]-w.frames[a][1])*f)*gainR;
    }
    void clear(){for(auto& v:voices_)v.file=-1;}
public:
    void stop(){clear();clock_.clear();}
    void process(Block block,const Studio& s,int selection,bool song,int trans,const SampleBank& bank,double sr,float* l,float* r,int frames){
        if(!l||!r||frames<=0||sr<=0||!std::isfinite(block.length)||block.length<=0){stop();return;}
        int cursor=0;double tickStep=block.length*Ticks/frames;
        clock_.process(block,[&](double from,double to){
            double a=from*Ticks,b=to*Ticks;int count=std::min(frames-cursor,int(std::lround((b-a)/tickStep)));if(count<=0)return;
            struct Trigger{int at,file;double pos,step,end;float l,r;};
            std::array<Trigger,1024> triggers{};size_t used=0;
            auto run=[&](const StudioPattern& p,int id,int base){
                if(p.mute||!p.source)return;
                int file=findWav(bank,p.sample);if(file<0)return;const auto& w=bank[file];
                if(p.source==2){
                    for(int i=0;i<count;++i){double tick=a+i*tickStep-base;if(tick<0||tick>=p.length)continue;
                        double pos=first(w,p)+tick/tickStep*w.rate/sr;if(pos<last(w,p))mix(w,pos,left(p),right(p),l,r,cursor+i);}
                }else for(auto n:p.notes){
                    int delay=(n.start/p.unit())%2?p.unit()*p.swing/100:0;double onset=base+n.start+delay;
                    if(onset<a-1e-8||onset>=b-1e-8||onset>=base+p.length||!plays(p,n,base,id)||used>=triggers.size())continue;
                    float vel=n.vel/127.f;int at=std::clamp(int(std::lround((onset-a)/tickStep)),0,count-1);
                    triggers[used++]={at,file,first(w,p),w.rate/sr*std::pow(2.,(n.pitch+trans-60)/12.),last(w,p),left(p)*vel,right(p)*vel};
                }
            };
            auto cycles=[&](const StudioPattern& p,int id,int start,int end){if(start>=b||end<=a||!p.source)return;for(int base=start+std::max(0,int((a-start)/p.length))*p.length;base<b&&base<end;base+=p.length)run(p,id,base);};
            if(song){for(const auto& c:s.clips){
                if(!s.tracks[c.route].audio||!s.audible(c.route)||c.start>=b||s.endOf(c)<=a)continue;
                if(c.audio()){
                    int file=findWav(bank,c.sample);if(file<0)continue;const auto& w=bank[file];
                    float gl=c.gain*.01f*std::min(1.f,(100-c.pan)/50.f),gr=c.gain*.01f*std::min(1.f,c.pan/50.f);
                    for(int i=0;i<count;++i){double tick=a+i*tickStep-c.start;if(tick<0||tick>=s.duration(c))continue;
                        double source=std::fmod(tick+c.offset,c.cycle);
                        // Fixed arrangement duration; WAV is not time-stretched.
                        mix(w,source*w.rate/(tickStep*sr),gl,gr,l,r,cursor+i);}
                }else{const auto& p=s.patterns[c.pattern];cycles(p,c.pattern,c.start-c.offset,s.endOf(c));}
            }}
            else if(s.valid(selection)&&a<1e9){const auto& p=s.patterns[selection];cycles(p,selection,0,1000000000);}
            std::sort(triggers.begin(),triggers.begin()+used,[](auto x,auto y){return x.at<y.at;});
            size_t j=0;for(int i=0;i<count;++i){
                while(j<used&&triggers[j].at<=i){auto t=triggers[j++];auto v=std::find_if(voices_.begin(),voices_.end(),[](auto x){return x.file<0;});if(v==voices_.end())v=voices_.begin();*v={t.file,t.pos,t.step,t.end,t.l,t.r};}
                for(auto& v:voices_)if(v.file>=0){if(v.file>=int(bank.size())||v.pos>=v.end)v.file=-1;else{mix(bank[v.file],v.pos,v.l,v.r,l,r,cursor+i);v.pos+=v.step;}}
            }cursor+=count;
        },[&]{clear();});
        for(int i=0;i<frames;++i){l[i]=std::clamp(l[i],-1.f,1.f);r[i]=std::clamp(r[i],-1.f,1.f);}
    }
};
}
