#include "mpc_export.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iterator>
int main() {
    jerzy::ExportJob j;
    j.pattern.steps={60,-1,64,-1,-1,-1,-1,-1};
    j.pattern.length=4;j.bars=1;j.transpose=2;j.pattern.velocity=127;
    auto s=jerzy::patternFile(j);
    assert(s.find("9223372036854775807")!=std::string::npos);
    assert(s.find("\"time\":0,\"len\":180,\"1\":62,\"2\":1")!=std::string::npos);
    assert(s.find("\"time\":3360,\"len\":180,\"1\":66")!=std::string::npos);
    assert(jerzy::exportRoot("/disk/VST2 Plugins/abc/VST/test.so")=="/disk/Jerzy Exports");
    assert(jerzy::exportRoot("/tmp/test.so").empty());
    char tmp[]="/tmp/jerzy-export-XXXXXX";
    assert(mkdtemp(tmp)); std::string dir=std::string(tmp)+"/out";
    assert(jerzy::savePattern(j,dir)==jerzy::ExportStatus::Saved);
    assert(jerzy::savePattern(j,dir)==jerzy::ExportStatus::Saved);
    int count=0; for(auto& f:std::filesystem::directory_iterator(dir)){
        std::ifstream in(f.path()); assert(std::string(std::istreambuf_iterator<char>(in),{})==s); ++count;
    } assert(count==2);
    j.pattern.steps.fill(-1);assert(jerzy::savePattern(j,dir)==jerzy::ExportStatus::Empty);
    std::filesystem::remove_all(tmp);
}
