#pragma once
#include "studio.hpp"
#include <string>
#include <map>
namespace jerzy {
// SMF1, 960 PPQ; one track per occupied arrangement row. Exact EOT, no bar rounding.
// This is an interchange file, not a native MPC project or automatic host insertion.
inline std::string songMidi(const Studio& s,double bpm,int transpose=0){
    struct E{int tick,status,pitch,velocity;};
    auto be=[](std::string& o,uint32_t v,int n){for(int i=n-1;i>=0;--i)o+=char(v>>(8*i));};
    auto vl=[](std::string& o,uint32_t v){unsigned char b[4];int n=0;b[n++]=v&127;while((v>>=7)&&n<4)b[n++]=(v&127)|128;while(n)o+=char(b[--n]);};
    auto meta=[&](std::string& o,int type,const std::string& data){o+=char(0xff);o+=char(type);vl(o,uint32_t(data.size()));o+=data;};
    auto chunk=[&](const std::string& data){std::string o="MTrk";be(o,uint32_t(data.size()),4);return o+data;};
    int end=s.end();if(end<=0)return {};
    std::vector<std::string> tracks;std::string conductor(1,'\0');meta(conductor,3,s.title);
    conductor+='\0';std::string tempo;be(tempo,uint32_t(std::clamp(std::lround(60000000/std::clamp(bpm,20.,999.)),1l,16777215l)),3);meta(conductor,0x51,tempo);
    vl(conductor,end);meta(conductor,0x2f,{});tracks.push_back(chunk(conductor));
    size_t count=0;
    for(int row=0;row<Tracks;++row){if(s.tracks[row].audio||!s.audible(row))continue;std::vector<E> events;
        for(const auto& c:s.clips){if(c.route!=row||c.audio()||c.start>=end)continue;const auto& p=s.patterns[c.pattern];if(p.source)continue;
            int limit=std::min(end,s.endOf(c));
            for(int base=c.start-c.offset;base<limit;base+=p.length)for(const auto& n:p.notes){
                if(!plays(p,n,base,c.pattern))continue;
                int on=base+n.start+((n.start/p.unit())%2?p.unit()*p.swing/100:0);
                int off=std::min({limit,base+p.length,on+n.len});
                if(on<c.start||on>=limit||on>=base+p.length||off<=on)continue;
                if(++count>1000000)return {}; // bounded export memory
                int route=s.tracks[row].midi,pitch=std::clamp(n.pitch+transpose,0,127);
                events.push_back({on,0x90|(route%16),pitch,n.vel});events.push_back({off,0x80|(route%16),pitch,0});
            }
        }
        if(events.empty())continue;
        std::sort(events.begin(),events.end(),[](auto a,auto b){return a.tick<b.tick||(a.tick==b.tick&&a.status<b.status);});
        std::string data(1,'\0');meta(data,3,s.trackName(row));data+='\0';meta(data,0x21,std::string(1,char(s.tracks[row].midi/16)));
        int last=0;for(auto e:events){vl(data,e.tick-last);last=e.tick;data+=char(e.status);data+=char(e.pitch);data+=char(e.velocity);}
        vl(data,end-last);meta(data,0x2f,{});tracks.push_back(chunk(data));
    }
    if(count==0)return {};
    std::string out="MThd";be(out,6,4);be(out,1,2);be(out,uint32_t(tracks.size()),2);be(out,Ticks,2);for(auto& t:tracks)out+=t;return out;
}
}
