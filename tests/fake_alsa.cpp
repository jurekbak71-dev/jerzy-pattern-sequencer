#include <alsa/asoundlib.h>
#include <atomic>

struct _snd_seq { int ports = 0; };
static std::atomic<int> received[3][8][16];
static std::atomic<bool> invalidPort;
static std::atomic<int> portCount;
static std::atomic<unsigned> lastNote[8][16];

extern "C" int snd_seq_open(snd_seq_t** handle, const char*, int, int) {
    *handle = new _snd_seq;
    return 0;
}
extern "C" int snd_seq_close(snd_seq_t* handle) { delete handle; return 0; }
extern "C" int snd_seq_set_client_name(snd_seq_t*, const char*) { return 0; }
extern "C" int snd_seq_create_simple_port(snd_seq_t* handle, const char* name, unsigned, unsigned) {
    int n=handle->ports++;if(n>=8||name[6]!=char('A'+n))invalidPort=true;portCount=handle->ports;return n;
}
extern "C" int snd_seq_event_output_direct(snd_seq_t*, snd_seq_event_t* event) {
    const int type = event->type == SND_SEQ_EVENT_NOTEON ? 0 :
                     event->type == SND_SEQ_EVENT_NOTEOFF ? 1 :
                     event->type == SND_SEQ_EVENT_CONTROLLER ? 2 : -1;
    const unsigned channel = type == 2 ? event->data.control.channel : event->data.note.channel;
    if (type < 0 || channel >= 16 || event->source.port >= 8 ||
        event->queue != SND_SEQ_QUEUE_DIRECT || event->dest.client != SND_SEQ_ADDRESS_SUBSCRIBERS) {
        invalidPort.store(true);
        return -1;
    }
    if (type == 0) lastNote[event->source.port][channel] = event->data.note.note * 128 + event->data.note.velocity;
    received[type][event->source.port][channel]++;
    return 0;
}
extern "C" int delivered(int type, int port, int channel) {
    return invalidPort.load() ? -1 : received[type][port][channel].load();
}
extern "C" unsigned last_note(int port, int channel) {
    return lastNote[port][channel].load();
}

extern "C" int created_ports(){return invalidPort.load()?-1:portCount.load();}
