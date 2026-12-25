#pragma once
#include "studio.hpp"
#include "mpc_export.hpp"
namespace jerzy {
inline std::string studioPatternFile(const StudioPattern& p,int id,int bars,int transpose) {
    std::ostringstream json;json.imbue(std::locale::classic());json.precision(17);
    json<<"{\"pattern\":{\"length\":9223372036854775807,\"events\":[";
    bool first=true;int limit=bars?bars*Bar:p.length;
    for(int base=0;base<limit;base+=p.length)for(auto n:p.notes){
        int delay=(n.start%Beat16==0&&(n.start/Beat16)%2)?Beat16*p.swing/100:0;
        if(base+n.start+delay>=limit||int(chanceHash(base+n.start,n.pitch,id)%100)>=p.chance)continue;
        if(!first)json<<',';
        first=false;
        json<<"{\"type\":2050,\"time\":"<<base+n.start+delay<<",\"len\":"<<std::min(n.len,limit-base-n.start-delay)<<",\"1\":"<<std::clamp(n.pitch+transpose,0,127)<<",\"2\":"<<(float(n.vel)/127.f)<<",\"3\":0,\"mod\":0,\"modVal\":0.5}";
    }
    if(first)return {};
    json<<"]}}\n";return json.str();
}
}
