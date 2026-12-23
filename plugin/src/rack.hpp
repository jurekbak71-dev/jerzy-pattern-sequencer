#pragma once
#include "scheduler.hpp"
#include <array>
#include <vector>

namespace jerzy {
struct RackLane {
    std::array<int,32> steps{};
    int port=0, channel=0, length=16, velocity=90, chance=100;
    bool mute=false, solo=false;
    RackLane() { steps.fill(-1); }
};
struct RackBank {
    std::array<RackLane,16> lanes{};
    int swing=0;
    RackBank() { for(int i=0;i<16;++i) lanes[i].channel=i; }
};
using RackProject=std::array<RackBank,16>;
inline double rackOnset(int step,int swing) { return step*0.25+(step%2)*0.25*swing/100.; }
inline int rackPitch(const RackLane& l,int step,int lane,int bank) {
    if(step<0) return -1;
    uint32_t h=uint32_t(step)*0x9e3779b9u+uint32_t(lane)*0x85ebca6bu+uint32_t(bank)*0xc2b2ae35u+0x27d4eb2du;
    h^=h>>16; h*=0x7feb352du; h^=h>>15; h*=0x846ca68bu; h^=h>>16;
    return int(h%100)<l.chance?l.steps[step%l.length]:-1;
}
inline std::vector<uint8_t> rackState(const RackProject& p) {
    std::vector<uint8_t> out{'J','R','B','1'};
    for(const auto& b:p) {
        out.push_back(b.swing);
        for(const auto& l:b.lanes) {
            for(int v:{l.port,l.channel,l.length,l.velocity,l.chance,int(l.mute),int(l.solo)}) out.push_back(v);
            for(int v:l.steps) out.push_back(v+1);
        }
    }
    return out;
}
inline bool readRackState(RackProject& p,const uint8_t* d,size_t n) {
    if(n!=4+16*(1+16*39)||d[0]!='J'||d[1]!='R'||d[2]!='B'||d[3]!='1') return false;
    RackProject tmp; size_t k=4;
    for(auto& b:tmp) {
        b.swing=d[k++]; if(b.swing>50) return false;
        for(auto& l:b.lanes) {
            l.port=d[k++]; l.channel=d[k++]; l.length=d[k++]; l.velocity=d[k++]; l.chance=d[k++];
            int m=d[k++],s=d[k++]; l.mute=m; l.solo=s;
            if(l.port>1||l.channel>15||l.length<1||l.length>32||l.velocity<1||l.velocity>127||l.chance>100||m>1||s>1) return false;
            for(auto& v:l.steps) { v=int(d[k++])-1; if(v>127) return false; }
        }
    }
    p=tmp;return true;
}
class RackScheduler {
    struct Voice { bool active=false; Message msg{}; double end=0; };
    std::array<Voice,16> voices_{};
    TransportWindow clock_;
    template<class Emit> void off(int i,Emit emit) {
        auto& v=voices_[i]; if(!v.active) return;
        v.active=false;
        for(const auto& other:voices_) if(other.active&&other.msg.port==v.msg.port&&other.msg.status==v.msg.status&&other.msg.data1==v.msg.data1) return;
        auto m=v.msg; m.status=(m.status&15)|0x80;m.data2=0;emit(m);
    }
    template<class Emit> void release(Emit emit) { for(int i=0;i<16;++i) off(i,emit); }
public:
    template<class Emit> void stop(Emit emit) {release(emit);clock_.clear();}
    template<class Emit> void process(Block block,const RackBank& bank,int bankIndex,int transpose,Emit emit) {
        bool solo=false; for(const auto& l:bank.lanes) solo|=l.solo;
        for(int i=0;i<16;++i) {
            const auto& l=bank.lanes[i];
            if(l.mute||(solo&&!l.solo)||voices_[i].msg.port!=l.port||(voices_[i].msg.status&15)!=l.channel) off(i,emit);
        }
        clock_.process(block,[&](double from,double to){
            if(to<=from)return;
            for(int step=std::max(0,int(std::floor(from*4))-1);step<=int(std::floor(to*4));++step) {
                double onset=rackOnset(step,bank.swing);
                if(onset<from-1e-10||onset>=to-1e-10) continue;
                for(int i=0;i<16;++i) if(voices_[i].end<=onset+1e-10)off(i,emit);
                for(int i=0;i<16;++i) {
                    const auto& l=bank.lanes[i]; if(l.mute||(solo&&!l.solo))continue;
                    int pitch=rackPitch(l,step,i,bankIndex); if(pitch<0)continue;
                    off(i,emit);
                    Message m{uint8_t(l.port),uint8_t(0x90|l.channel),uint8_t(std::clamp(pitch+transpose,0,127)),uint8_t(l.velocity)};
                    bool shared=false;
                    for(const auto& v:voices_) if(v.active&&v.msg.port==m.port&&v.msg.status==m.status&&v.msg.data1==m.data1) shared=true;
                    voices_[i]={true,m,onset+0.125};
                    if(!shared)emit(m);
                }
            }
            for(int i=0;i<16;++i)if(voices_[i].end<to-1e-10)off(i,emit);
        },[&]{release(emit);});
    }
};
}
