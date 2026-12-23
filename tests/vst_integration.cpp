#include "mpc_vst2_abi.h"
#include <cassert>
#include <chrono>
#include <dlfcn.h>
#include <thread>
#include <vector>
#include <filesystem>
#include <fstream>
#include <iterator>

using namespace std::chrono_literals;

static VstTimeInfo transport{};
static VstIntPtr host(AEffect*, VstInt32 opcode, VstInt32, VstIntPtr, void*, float) {
    if (opcode == audioMasterVersion) return 2400;
    if (opcode == audioMasterGetTime) return reinterpret_cast<VstIntPtr>(&transport);
    return 0;
}

int main(int argc, char** argv) {
    assert(argc == 2);
    void* fake = dlopen("libasound.so.2", RTLD_NOW | RTLD_LOCAL);
    assert(fake);
    auto delivered = reinterpret_cast<int(*)(int, int, int)>(dlsym(fake, "delivered"));
    assert(delivered);
    void* library = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
    assert(library);
    auto entry = reinterpret_cast<AEffect*(*)(audioMasterCallback)>(dlsym(library, "VSTPluginMain"));
    assert(entry);
    for (int run = 0; run < 8; ++run) {
        auto* plugin = entry(host);
        assert(plugin && plugin->numOutputs == 2);
        plugin->dispatcher(plugin, effOpen, 0, 0, nullptr, 0);
        plugin->dispatcher(plugin, effSetSampleRate, 0, 0, nullptr, 44100);
        plugin->dispatcher(plugin, effMainsChanged, 0, 1, nullptr, 0);
        plugin->setParameter(plugin, 1, 1);
        transport.tempo = 120;
        transport.ppqPos = 0;
        transport.flags = kVstPpqPosValid | kVstTempoValid | kVstTransportPlaying;
        float left[128]{}, right[128]{};
        float* audio[] = {left, right};
        const auto until = std::chrono::steady_clock::now() + 1s;
        while (delivered(0, 1, 15) < (run + 1) * 2 && std::chrono::steady_clock::now() < until) {
            left[0] = right[0] = 1.0f;
            plugin->processReplacing(plugin, nullptr, audio, 128);
            assert(left[0] == 0 && right[0] == 0);
            std::this_thread::sleep_for(1ms);
        }
        for (int ch = 0; ch < 16; ++ch) assert(delivered(0, ch / 8, ch) == (run + 1) * 2);
        transport.flags &= ~kVstTransportPlaying;
        plugin->processReplacing(plugin, nullptr, audio, 128);
        const auto release = std::chrono::steady_clock::now() + 1s;
        while (delivered(1, 1, 15) < (run + 1) * 2 && std::chrono::steady_clock::now() < release) {
            std::this_thread::sleep_for(1ms);
        }
        for (int ch = 0; ch < 16; ++ch) assert(delivered(1, ch / 8, ch) == (run + 1) * 2);
        plugin->setParameter(plugin, 4, 1);
        plugin->processReplacing(plugin, nullptr, audio, 128);
        const auto deadline = std::chrono::steady_clock::now() + 1s;
        while (delivered(2, 1, 15) < (run + 1) * 3 && std::chrono::steady_clock::now() < deadline) {
            std::this_thread::sleep_for(1ms);
        }
        for (int ch = 0; ch < 16; ++ch) assert(delivered(2, ch / 8, ch) == (run + 1) * 3);
        plugin->dispatcher(plugin, effMainsChanged, 0, 0, nullptr, 0);
        plugin->dispatcher(plugin, effClose, 0, 0, nullptr, 0);
    }
    auto lastNote = reinterpret_cast<unsigned(*)(int, int)>(dlsym(fake, "last_note"));
    assert(lastNote);
    auto* source = entry(host);
    source->setParameter(source, 1, 1);
    source->setParameter(source, 5, 1);
    source->setParameter(source, 6, 1);          // Pattern A: port B
    source->setParameter(source, 7, 3.0f / 15);  // channel 4
    source->setParameter(source, 8, 2.0f / 7);   // three steps
    source->setParameter(source, 9, 69.0f / 126); // velocity 70
    source->setParameter(source, 10, 61.0f / 128); // MIDI note 60
    void* bytes = nullptr;
    auto size = source->dispatcher(source, effGetChunk, 0, 0, &bytes, 0);
    assert(bytes && size > 0);
    const auto* begin = static_cast<const uint8_t*>(bytes);
    std::vector<uint8_t> chunk(begin, begin + size);
    source->dispatcher(source, effClose, 0, 0, nullptr, 0);

    auto* restored = entry(host);
    assert(restored->dispatcher(restored, effSetChunk, 0, size, chunk.data(), 0) == 1);
    assert(restored->getParameter(restored, 8) == 2.0f / 7);
    restored->dispatcher(restored, effSetSampleRate, 0, 0, nullptr, 44100);
    restored->dispatcher(restored, effMainsChanged, 0, 1, nullptr, 0);
    transport.ppqPos = 0;
    transport.flags |= kVstTransportPlaying;
    float left[128]{}, right[128]{};
    float* audio[] = {left, right};
    auto deadline = std::chrono::steady_clock::now() + 1s;
    while ((delivered(0, 1, 3) < 1 || delivered(0, 1, 8) < 17) && std::chrono::steady_clock::now() < deadline) {
        restored->processReplacing(restored, nullptr, audio, 128);
        std::this_thread::sleep_for(1ms);
    }
    assert(delivered(0, 1, 3) == 1 && lastNote(1, 3) == 60 * 128 + 70);
    assert(delivered(0, 1, 8) == 17 && lastNote(1, 8) == 48 * 128 + 90);
    restored->setParameter(restored, 4, 1);
    restored->processReplacing(restored, nullptr, audio, 128);
    deadline = std::chrono::steady_clock::now() + 1s;
    while (delivered(2, 1, 3) < 3 && std::chrono::steady_clock::now() < deadline) {
        std::this_thread::sleep_for(1ms);
    }
    assert(delivered(2, 1, 3) == 3);
    restored->dispatcher(restored, effMainsChanged, 0, 0, nullptr, 0);
    restored->dispatcher(restored, effClose, 0, 0, nullptr, 0);

    auto* arranged = entry(host);
    arranged->dispatcher(arranged, effSetSampleRate, 0, 0, nullptr, 44100);
    arranged->dispatcher(arranged, effMainsChanged, 0, 1, nullptr, 0);
    arranged->setParameter(arranged, 1, 1);
    arranged->setParameter(arranged, 30, 1);
    transport.ppqPos = 0;
    transport.flags |= kVstTransportPlaying;
    const int drumBefore = delivered(0, 0, 0);
    const int bassBefore = delivered(0, 1, 0);
    deadline = std::chrono::steady_clock::now() + 1s;
    while ((delivered(0, 0, 0) == drumBefore || delivered(0, 1, 0) == bassBefore) &&
           std::chrono::steady_clock::now() < deadline) {
        arranged->processReplacing(arranged, nullptr, audio, 128);
        std::this_thread::sleep_for(1ms);
    }
    assert(delivered(0, 0, 0) > drumBefore && lastNote(0, 0) == 36 * 128 + 110);
    assert(delivered(0, 1, 0) > bassBefore && lastNote(1, 0) == 48 * 128 + 96);
    transport.ppqPos = 8.5;
    deadline = std::chrono::steady_clock::now() + 1s;
    while (lastNote(0, 0) != 42 * 128 + 75 && std::chrono::steady_clock::now() < deadline) {
        arranged->processReplacing(arranged, nullptr, audio, 128);
        std::this_thread::sleep_for(1ms);
    }
    assert(lastNote(0, 0) == 42 * 128 + 75);
    arranged->dispatcher(arranged, effMainsChanged, 0, 0, nullptr, 0);
    arranged->dispatcher(arranged, effClose, 0, 0, nullptr, 0);

    // Real VST MIDI input -> ALSA output, independent of transport.
    auto* live=entry(host);
    live->dispatcher(live,effSetSampleRate,0,0,nullptr,44100);
    live->dispatcher(live,effMainsChanged,0,1,nullptr,0);
    live->setParameter(live,1,1);
    live->setParameter(live,31,1);
    transport.flags &= ~kVstTransportPlaying;
    // Allow worker to open ALSA.
    for(int i=0;i<30;++i){live->processReplacing(live,nullptr,audio,128);std::this_thread::sleep_for(1ms);}
    auto send=[&](int status,int pitch,int vel){
        VstMidiEvent note{}; note.type=kVstMidiType; note.byteSize=sizeof(note);
        note.midiData[0]=static_cast<char>(status);note.midiData[1]=static_cast<char>(pitch);note.midiData[2]=static_cast<char>(vel);
        VstEvents events{};events.numEvents=1;events.events[0]=reinterpret_cast<VstEvent*>(&note);
        live->dispatcher(live,effProcessEvents,0,0,&events,0);
        live->processReplacing(live,nullptr,audio,128);
    };
    for(auto pitch:{60,72}){
        const int vel=pitch==60?35:115;
        send(0x90,pitch,vel);
        auto limit=std::chrono::steady_clock::now()+1s;
        while(lastNote(0,0)!=unsigned(pitch*128+vel)&&std::chrono::steady_clock::now()<limit)std::this_thread::sleep_for(1ms);
        assert(lastNote(0,0)==unsigned(pitch*128+vel));
        const int before=delivered(1,0,0);
        send(0x80,pitch,0);
        limit=std::chrono::steady_clock::now()+1s;
        while(delivered(1,0,0)==before&&std::chrono::steady_clock::now()<limit)std::this_thread::sleep_for(1ms);
        assert(delivered(1,0,0)==before+1);
    }
    live->dispatcher(live,effClose,0,0,nullptr,0);
    auto* exporter=entry(host);
    exporter->dispatcher(exporter,effSetSampleRate,0,0,nullptr,44100);
    exporter->dispatcher(exporter,effMainsChanged,0,1,nullptr,0);
    transport.flags &= ~kVstTransportPlaying;
    exporter->processReplacing(exporter,nullptr,audio,128);
    exporter->setParameter(exporter,10,61.0f/128); // A step 1 = MIDI 60
    exporter->setParameter(exporter,34,1);
    exporter->processReplacing(exporter,nullptr,audio,128);
    const auto root=std::filesystem::path(argv[1]).parent_path().parent_path().parent_path().parent_path()/"Jerzy Exports";
    deadline=std::chrono::steady_clock::now()+2s;
    std::string file;
    while(std::chrono::steady_clock::now()<deadline) {
        if(std::filesystem::exists(root))
            for(auto& f:std::filesystem::directory_iterator(root)) {
                std::ifstream in(f.path());
                file.assign(std::istreambuf_iterator<char>(in),{});
            }
        if(file.find("]}}")!=std::string::npos) break;
        std::this_thread::sleep_for(10ms);
    }
    assert(file.find("\"time\":0,\"len\":180,\"1\":60")!=std::string::npos);
    exporter->dispatcher(exporter,effMainsChanged,0,0,nullptr,0);
    exporter->dispatcher(exporter,effClose,0,0,nullptr,0);
    auto* rack=entry(host);
    rack->setParameter(rack,36,1);
    rack->setParameter(rack,37,1); // bank 16
    rack->setParameter(rack,38,1); // track 16
    rack->setParameter(rack,39,1);
    rack->setParameter(rack,41,1);
    rack->setParameter(rack,49,76.f/128); // pitch 75
    rack->setParameter(rack,80,81.f/128); // pitch 80
    rack->setParameter(rack,38,0);
    assert(rack->getParameter(rack,49)==0);
    rack->setParameter(rack,38,1);
    assert(rack->getParameter(rack,80)==81.f/128);
    size=rack->dispatcher(rack,effGetChunk,0,0,&bytes,0);
    begin=static_cast<const uint8_t*>(bytes);chunk.assign(begin,begin+size);
    rack->dispatcher(rack,effClose,0,0,nullptr,0);
    rack=entry(host);
    assert(rack->dispatcher(rack,effSetChunk,0,size,chunk.data(),0)==1);
    assert(rack->getParameter(rack,80)==81.f/128);
    rack->dispatcher(rack,effSetSampleRate,0,0,nullptr,44100);
    rack->dispatcher(rack,effMainsChanged,0,1,nullptr,0);
    rack->setParameter(rack,1,1);
    transport.ppqPos=0;transport.flags|=kVstTransportPlaying;
    const int rackBefore=delivered(0,1,15);
    deadline=std::chrono::steady_clock::now()+1s;
    while(delivered(0,1,15)==rackBefore&&std::chrono::steady_clock::now()<deadline) {
        rack->processReplacing(rack,nullptr,audio,128);std::this_thread::sleep_for(1ms);
    }
    assert(delivered(0,1,15)==rackBefore+1&&lastNote(1,15)==75*128+90);
    transport.flags&=~kVstTransportPlaying;
    rack->processReplacing(rack,nullptr,audio,128);
    rack->setParameter(rack,47,0); // copy to bank 1
    rack->setParameter(rack,48,1);
    rack->processReplacing(rack,nullptr,audio,128);
    rack->setParameter(rack,48,0);
    rack->setParameter(rack,37,0);
    assert(rack->getParameter(rack,80)==81.f/128);
    rack->processReplacing(rack,nullptr,audio,128);
    rack->setParameter(rack,33,1.f/15);
    rack->setParameter(rack,34,1);
    rack->processReplacing(rack,nullptr,audio,128);
    deadline=std::chrono::steady_clock::now()+2s;
    file.clear();
    while(std::chrono::steady_clock::now()<deadline) {
        for(auto& f:std::filesystem::directory_iterator(root)) {
            if(f.path().filename().string().find("Jerzy-R1-T16-")!=0)continue;
            std::ifstream in(f.path());file.assign(std::istreambuf_iterator<char>(in),{});
        }
        if(file.find("]}}")!=std::string::npos)break;
        std::this_thread::sleep_for(10ms);
    }
    assert(file.find("\"time\":7440,\"len\":120,\"1\":80")!=std::string::npos);
    rack->dispatcher(rack,effClose,0,0,nullptr,0);
    dlclose(library);
    dlclose(fake);
}
