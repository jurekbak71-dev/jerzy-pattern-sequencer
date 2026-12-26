#include "studio_record.hpp"
#include <cassert>
#include <filesystem>
#include <iostream>
using namespace jerzy;
int main(){
    SongRecorder rec;assert(rec.arm(2,1024));float a[128],b[128];std::fill_n(a,128,.25f);std::fill_n(b,128,-.5f);
    rec.capture(false,0,10,44100,a,b,128);assert(rec.state==SongRecorder::Armed);
    for(int k=0;k<4;++k)rec.capture(true,480+k*10,10,44100,a,b,128);
    rec.requestStop();rec.capture(true,520,10,44100,a,b,128);assert(rec.state==SongRecorder::Ready);
    Wav w;int row=0,at=0,len=0;assert(rec.take(w,row,at,len));assert(row==2&&at==480&&len==40&&w.frames.size()==512);
    assert(w.frames[0][0]==.25f&&w.frames[0][1]==-.5f);
    auto dir=std::filesystem::temp_directory_path()/("jerzy_record_test_"+std::to_string(getpid()));
    auto path=saveRecording(dir.string(),w);assert(!path.empty());Wav read;assert(loadWav(path,read));assert(read.rate==44100&&read.frames.size()==512&&std::abs(read.frames[0][0]-.25f)<.001f&&std::abs(read.frames[0][1]+.5f)<.001f);
    std::filesystem::remove_all(dir);rec.state=SongRecorder::Saved;
    assert(rec.arm(3,128));rec.capture(true,0,10,44100,a,b,128);assert(rec.state==SongRecorder::Ready);
    std::cout<<"Audio input recorder, exact position/length, stereo WAV disk write and capacity: PASS\n";
}
