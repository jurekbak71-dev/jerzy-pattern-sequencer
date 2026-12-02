#include "mpc_vst2_abi.h"
#include <cassert>
#include <chrono>
#include <dlfcn.h>
#include <thread>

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
    dlclose(library);
    dlclose(fake);
}
