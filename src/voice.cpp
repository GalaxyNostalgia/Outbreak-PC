// Voice chat (voice.h). 16,000 samples a second in packets of 20 ms, 4 bits a sample (IMA ADPCM: 64 kbit/s, no library needed). A packet: its length
// (2 bytes, low first), whose it is (the server writes that), its number, the coder's state (3 bytes), the samples.
#include "voice.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#ifdef HAVE_SDL2
#include <SDL.h>
#endif

extern "C" {
#include "audio.h"
#include "keys.h"
#include "lobby.h"
#include "log.h"
#include "net.h"
#include "settings.h"
extern uint32_t pc_vblank_count;
extern uint8_t D_00476DD0[];            // the characters (decomp object.h)
extern int8_t D_0048BF60[];             // the game's state: 2: play
extern uint8_t *D_0023BD90;             // the zones of the room that we are in (doors and more)
int voice_mute[4];
}

namespace {

constexpr int kRate = 16000, kSamples = kRate / 50, kHead = 7, kPacket = kHead + kSamples / 2;
constexpr int kRing = kRate, kEarly = kRate / 10, kLate = kRate * 2 / 5;        // a voice begins with 0.1 s in hand; more than 0.4 s is skipped

// --- the coder
const int16_t kStep[89] = {
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337,
    371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484,
    7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767};
struct Coder {
    int value = 0, index = 0;
    void step(int code) {
        const int s = kStep[index], d = (s >> 3) + (code & 4 ? s : 0) + (code & 2 ? s >> 1 : 0) + (code & 1 ? s >> 2 : 0);
        value = std::clamp(value + (code & 8 ? -d : d), -32768, 32767);
        index = std::clamp(index + (code & 4 ? 2 * (code & 3) + 2 : -1), 0, 88);
    }
    int code(int x) {
        int d = x - value, c = 0, s = kStep[index];
        if (d < 0) c = 8, d = -d;
        if (d >= s) c |= 4, d -= s;
        if (d >= s >> 1) c |= 2, d -= s >> 1;
        if (d >= s >> 2) c |= 1;
        step(c);
        return c;
    }
};

// --- the others: what has come and isn't played yet. The game's thread writes, the audio thread reads, both under audio_lock().
struct Voice {
    float ring[kRing];
    int from = 0, have = 0;             // the next sample to play; how many there are
    bool on = false;                    // being played (it waits for kEarly first)
    int third = 0;                      // three of the mixer's samples for each of ours
    float a = 0, b = 0, low = 0;        // the samples before and after, and the muffled one
    float gain = 0, want = 0;           // how loud, and how loud it is to become
    bool muffled = false;
    uint32_t last = 0;                  // the v-blank of the last packet
};
Voice voices[4];

// --- the line
int line = -1, my_seat;
char where[64], word[40];               // the server, and its word for our seat; "" when there is no match
bool said_hello;
uint32_t again;                         // when to try once more
uint8_t in[kPacket * 4];
int nin;
uint8_t number;
uint32_t sent;                          // the v-blank of our last packet
const char *state = "Voices: the match has none.";

// --- the microphone
int16_t mic[kSamples];
int nmic;
Coder coder;
[[maybe_unused]] uint32_t tried;                         // when the options window last asked how loud it is
#ifdef HAVE_SDL2
SDL_AudioDeviceID dev;
bool no_mic;
#endif
#ifdef OUTBREAK_REMOTE
int tone;                               // tests: a tone of so many Hz instead of a microphone, always talking
#endif

bool open_mic() {
#ifdef HAVE_SDL2
    if (dev) return true;
    if (no_mic) return false;
    SDL_AudioSpec want = {}, have = {};
    want.freq = kRate;
    want.format = AUDIO_S16SYS;
    want.channels = 1;
    want.samples = 512;
    dev = SDL_OpenAudioDevice(nullptr, 1, &want, &have, 0);
    if (!dev) {
        no_mic = true;                  // (asked again when the chat is switched on again)
        log_warn("voice: no microphone (%s)", SDL_GetError());
        return false;
    }
    log_info("voice: the microphone is open");
    SDL_PauseAudioDevice(dev, 0);
    return true;
#else
    return false;
#endif
}

void close_mic() {
#ifdef HAVE_SDL2
    if (dev) {
        SDL_CloseAudioDevice(dev);
        log_info("voice: the microphone is closed");
    }
    dev = 0;
    no_mic = false;
#endif
    nmic = 0;
}

int hear(int16_t *p, int most) {        // what the microphone has
#ifdef OUTBREAK_REMOTE
    if (tone) {
        static uint32_t v, at;
        const int n = v == pc_vblank_count ? 0 : std::min(most, 267);
        v = pc_vblank_count;
        for (int i = 0; i < n; i++, at++) p[i] = static_cast<int16_t>(12000 * std::sin(6.2831853 * tone * at / kRate));
        return n;
    }
#endif
#ifdef HAVE_SDL2
    return dev ? static_cast<int>(SDL_DequeueAudio(dev, p, static_cast<Uint32>(most) * 2) / 2) : 0;
#else
    (void)p, (void)most;
    return 0;
#endif
}

void hang_up(const char *why) {
    if (line >= 0) net_close(line);
    line = -1;
    nin = 0;
    said_hello = false;
    state = why;
    again = pc_vblank_count + 300;
}

void talk(bool pressed) {
    if (!open_mic() && !
#ifdef OUTBREAK_REMOTE
        tone
#else
        0
#endif
    ) return;
    int16_t b[kSamples];
    for (int n; (n = hear(b, kSamples)) > 0;) {
        if (!pressed) { nmic = 0; continue; }           // thrown away, here
        for (int i = 0; i < n; i++) {
            mic[nmic++] = b[i];
            if (nmic < kSamples) continue;
            nmic = 0;
            uint8_t p[kPacket] = {kPacket & 0xFF, kPacket >> 8, static_cast<uint8_t>(my_seat), number++, static_cast<uint8_t>(coder.value), static_cast<uint8_t>(coder.value >> 8),
                                  static_cast<uint8_t>(coder.index)};
            for (int k = 0; k < kSamples; k++) p[kHead + k / 2] |= static_cast<uint8_t>(coder.code(mic[k]) << (k & 1 ? 4 : 0));
            net_put(line, p, kPacket);  // (what doesn't fit is lost: late words are worth nothing)
            sent = pc_vblank_count;
        }
    }
}

void takes(const uint8_t *p) {
    const int who = p[2] & 3;
    if (who == my_seat || p[6] > 88) return;
    Voice &v = voices[who];
    v.last = pc_vblank_count;
    if (voice_mute[who]) return;
    Coder c;
    c.value = static_cast<int16_t>(p[4] | p[5] << 8), c.index = p[6];
    audio_lock();
    if (v.have > kLate) {               // too far behind: on from here
        const int skip = v.have - kEarly;
        v.from = (v.from + skip) % kRing, v.have -= skip;
    }
    for (int k = 0; k < kSamples; k++) {
        c.step(p[kHead + k / 2] >> (k & 1 ? 4 : 0) & 15);
        v.ring[(v.from + v.have++) % kRing] = static_cast<float>(c.value) / 32768.0f;
    }
    if (v.have >= kEarly) v.on = true;
    audio_unlock();
}

// A room behind one of our room's doors?
bool next_door(int room) {
    int n = 0;
    for (const uint8_t *z = D_0023BD90; z && n < 200; n++) {
        int32_t p[14];
        memcpy(p, z + 0x40, sizeof p);
        const int kind = z[0x30];
        if ((kind == 0 || kind == 1) && p[1] == room) return true;
        if (kind == 6 && p[6] == room) return true;
        memcpy(&z, z + 0x28, 4);
    }
    return false;
}

// How loud each of them is: by where he stands. Everybody is heard alike while we don't play (films, loading, results).
void places() {
    const bool play = D_0048BF60[0] == 2 && !settings.voice_radio;
    const uint8_t *me = D_00476DD0 + my_seat * 0x10E0;
    uint16_t room;
    float a[3];
    memcpy(&room, me + 0x1E2, 2);
    memcpy(a, me + 0x38, 12);
    for (int i = 0; i < 4; i++) {
        if (i == my_seat) continue;
        const uint8_t *him = D_00476DD0 + i * 0x10E0;
        uint16_t there;
        float b[3], g = 1;
        bool muffled = false;
        memcpy(&there, him + 0x1E2, 2);
        memcpy(b, him + 0x38, 12);
        if (play && room && there) {
            if (there == room) {
                const float d = std::sqrt((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2]));
                g = std::clamp(1.15f - d / 2000.0f, 0.3f, 1.0f);        // (about centimetres: full to three metres, then less, never lost)
            } else {
                muffled = next_door(there);
                g = muffled ? 0.35f : 0.0f;
            }
        }
        if (voice_mute[i]) g = 0;
        audio_lock();
        voices[i].want = g * static_cast<float>(settings.voice_volume) / 100.0f;
        voices[i].muffled = muffled;
        if (voices[i].have && !voices[i].on && pc_vblank_count - voices[i].last > 9) voices[i].on = true;       // the end of a short word
        audio_unlock();
    }
}

}  // namespace

extern "C" void voice_begin(const char *server, const char *key, int seat) {
    voice_end();
    snprintf(where, sizeof where, "%s", server);
    snprintf(word, sizeof word, "%s", key);
    my_seat = seat & 3;
    memset(voice_mute, 0, sizeof voice_mute);
    again = pc_vblank_count;
}

extern "C" void voice_end(void) {
    hang_up("Voices: there is no match.");
    word[0] = 0;
    close_mic();
    audio_lock();
    for (Voice &v : voices) v = Voice{};
    audio_unlock();
}

extern "C" void voice_vblank(void) {
#ifdef HAVE_SDL2
    if (dev && line < 0 && SDL_GetTicks() - tried > 500) close_mic();
#endif
    if (!word[0]) return;
    if (!settings.voice) {
        if (line >= 0) hang_up("Off."), close_mic();
        again = pc_vblank_count;
        return;
    }
    if (line < 0) {
        if (static_cast<int32_t>(pc_vblank_count - again) < 0) return;
        char host[64];
        snprintf(host, sizeof host, "%s", where);
        int port = LOBBY_PORT;
        if (char *c = strchr(host, ':')) *c = 0, port = atoi(c + 1);
        line = net_open(host, static_cast<uint16_t>(port));
        if (line < 0) return hang_up("The server can't be reached.");
        state = "Connecting...";
    }
    const int s = net_state(line);
    if (s == NET_CONNECTING) return;
    if (s != NET_UP) return hang_up("The connection for voices is lost; it is tried again.");
    if (!said_hello) {
        char h[60];
        const int n = snprintf(h, sizeof h, "VOICE %s\n", word);
        net_put(line, h, n);
        said_hello = true;
        state = "Connected.";
        log_info("voice: connected");
    }
    talk(keys_talk() != 0
#ifdef OUTBREAK_REMOTE
         || tone
#endif
    );
    for (int n; (n = net_take(line, in + nin, static_cast<int>(sizeof in) - nin)) > 0;) {
        nin += n;
        int at = 0;
        while (nin - at >= 2) {
            if ((in[at] | in[at + 1] << 8) != kPacket) return hang_up("The server said something that makes no sense.");
            if (nin - at < kPacket) break;
            takes(in + at);
            at += kPacket;
        }
        memmove(in, in + at, static_cast<size_t>(nin -= at));
    }
    places();
}

extern "C" void voice_mix(float *mix, int frames) {
    for (Voice &v : voices) {
        if (!v.on) continue;
        for (int i = 0; i < frames; i++) {
            if (v.third == 0) {
                v.a = v.b;
                if (v.have) v.b = v.ring[v.from], v.from = (v.from + 1) % kRing, v.have--;
                else v.b = 0, v.on = false;
            }
            float x = v.a + (v.b - v.a) * static_cast<float>(v.third) / 3.0f;
            v.third = (v.third + 1) % 3;
            v.low += (x - v.low) * 0.09f;               // about 700 Hz
            if (v.muffled) x = v.low * 1.5f;
            v.gain += (v.want - v.gain) * 0.002f;
            mix[2 * i] += x * v.gain;
            mix[2 * i + 1] += x * v.gain;
            if (!v.on && !v.third) break;
        }
    }
}

extern "C" int voice_speaks(int seat) {
    if (line < 0) return 0;
    if (seat == my_seat) return sent && pc_vblank_count - sent < 12;
    const Voice &v = voices[seat & 3];
    return v.last && pc_vblank_count - v.last < 18 && v.want > 0;
}

extern "C" const char *voice_state(void) {
#ifdef HAVE_SDL2
    if (line >= 0 && no_mic) return "Connected. There is no microphone: you hear the others, but they don't hear you.";
#endif
    return state;
}

extern "C" float voice_try(void) {
    if (!open_mic()) return -1;
#ifdef HAVE_SDL2
    static float loud;
    tried = SDL_GetTicks();
    int16_t b[kSamples];
    loud *= 0.92f;
    for (int n; (n = hear(b, kSamples)) > 0;)
        for (int i = 0; i < n; i++) loud = std::max(loud, std::fabs(static_cast<float>(b[i])) / 32768.0f);
    return loud;
#else
    return 0;
#endif
}

#ifdef OUTBREAK_REMOTE
extern "C" void voice_tone(int hz) { tone = hz; }       // (tests)
#endif
