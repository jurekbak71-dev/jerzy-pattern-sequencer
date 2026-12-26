#pragma once
#include "pattern_scheduler.hpp"
#include "rack.hpp"
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <dlfcn.h>
#include <fcntl.h>
#include <sstream>
#include <locale>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

namespace jerzy {
enum class ExportStatus { Idle, Busy, Saved, Empty, PathError, WriteError, StopFirst };
struct ExportJob { Pattern pattern; int bars=1, transpose=0, lane=0; bool rack=false; RackLane rackLane{}; int bank=0, swing=0; };

// Same sixteenth-note spacing and 75% gate as PatternScheduler.
inline std::string patternFile(const ExportJob& job) {
    std::ostringstream json;
    json.imbue(std::locale::classic());
    json.precision(17);
    json << "{\"pattern\":{\"length\":9223372036854775807,\"events\":[";
    bool first=true;
    for(int step=0;step<std::clamp(job.bars,1,16)*16;++step) {
        const int pitch=job.rack?rackPitch(job.rackLane,step,job.lane,job.bank):job.pattern.steps[step%std::clamp(job.pattern.length,1,Pattern::stepCount)];
        if(pitch<0) continue;
        if(!first) json << ',';
        first=false;
        json << "{\"type\":2050,\"time\":" << (job.rack?int(std::lround(rackOnset(step,job.swing)*960)):step*240) << ",\"len\":" << (job.rack?120:180) << ",\"1\":"
             << std::clamp(pitch+job.transpose,0,127) << ",\"2\":"
             << (float(std::clamp<int>(job.rack?job.rackLane.velocity:job.pattern.velocity,1,127))/127.0f)
             << ",\"3\":0,\"mod\":0,\"modVal\":0.5}";
    }
    if(first) return {};
    json << "]}}\n";
    return json.str();
}
inline std::string exportRoot(const std::string& path) {
    const auto at=path.rfind("/VST2 Plugins/");
    if(at==std::string::npos || path.empty() || path.front()!='/') return {};
    return path.substr(0,at)+"/Jerzy Exports";
}
// Writes only a new uniquely named file. No existing pattern is replaced.
inline ExportStatus savePatternData(const std::string& data,const std::string& directory,const std::string& prefix,const std::string& extension=".mpcpattern") {
    if(data.empty()) return ExportStatus::Empty;
    if(directory.empty()) return ExportStatus::PathError;
    if(mkdir(directory.c_str(),0755)!=0 && errno!=EEXIST) return ExportStatus::PathError;
    int dir=open(directory.c_str(),O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);
    if(dir<0) return ExportStatus::PathError;
    for(int i=0;i<1000;++i) {
        const auto name=prefix+std::to_string(std::time(nullptr))+"-"+std::to_string(i)+extension;
        int fd=openat(dir,name.c_str(),O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW|O_CLOEXEC,0644);
        if(fd<0) { if(errno==EEXIST) continue; close(dir); return ExportStatus::WriteError; }
        size_t pos=0;
        while(pos<data.size()) {
            auto n=write(fd,data.data()+pos,data.size()-pos);
            if(n<0 && errno==EINTR) continue;
            if(n<=0) break;
            pos+=static_cast<size_t>(n);
        }
        bool ok=pos==data.size() && fsync(fd)==0;
        if(close(fd)!=0) ok=false;
        if(!ok) unlinkat(dir,name.c_str(),0);
        close(dir);
        return ok?ExportStatus::Saved:ExportStatus::WriteError;
    }
    close(dir);
    return ExportStatus::WriteError;
}
inline ExportStatus savePattern(const ExportJob& job,const std::string& directory) {
    return savePatternData(patternFile(job),directory,std::string("Jerzy-")+(job.rack?("R"+std::to_string(job.bank+1)+"-T"+std::to_string(job.lane+1)+"-"):(job.lane==0?"A-":"B-")));
}
inline std::string moduleExportRoot() {
    Dl_info info{};
    if(!dladdr(reinterpret_cast<const void*>(&moduleExportRoot),&info) || !info.dli_fname) return {};
    char* resolved=realpath(info.dli_fname,nullptr);
    if(!resolved) return {};
    const auto dir=exportRoot(resolved);
    free(resolved);
    return dir;
}
}
