/* Sound output: see audio.h. */
#include "audio.h"
#include "voice.h"
#include "settings.h"
extern "C" {
#include "log.h"
}

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef HAVE_SDL2
#define SDL_MAIN_HANDLED
#include <SDL.h>
#endif

extern "C" uint32_t pc_vblank_count;

namespace {

constexpr int kMaxFrames = 1024;        /* mixed at once */

bool g_headless = true;
uint64_t g_frames;                      /* mixed so far */
FILE *g_wav;
uint32_t g_wav_bytes;
#ifdef HAVE_SDL2
SDL_AudioDeviceID g_dev;
int g_dev_frames;
volatile bool g_in_front = true;
uint64_t g_cb_count, g_cb_frames;       /* when the last callback came, and the frames mixed before it */
#endif

void put32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24); }

/* The header is written again every second, so the file is good even if the program is killed. */
void wav_header() {
    uint8_t h[44] = {'R', 'I', 'F', 'F', 0, 0, 0, 0, 'W', 'A', 'V', 'E', 'f', 'm', 't', ' ', 16, 0, 0, 0, 1, 0, 2, 0};
    put32(h + 4, 36 + g_wav_bytes);
    put32(h + 24, AUDIO_RATE);
    put32(h + 28, AUDIO_RATE * 4);
    h[32] = 4;
    h[34] = 16;
    memcpy(h + 36, "data", 4);
    put32(h + 40, g_wav_bytes);
    fseek(g_wav, 0, SEEK_SET);
    fwrite(h, 1, sizeof h, g_wav);
    fseek(g_wav, 0, SEEK_END);
}

void wav_write(const float *mix, int frames) {
    if (!g_wav || g_wav_bytes > 0xF0000000u) return;
    uint8_t out[kMaxFrames * 4];
    for (int i = 0; i < frames * 2; i++) {
        int v = (int)lrintf(mix[i] * 32767.0f);
        out[2 * i] = (uint8_t)v;
        out[2 * i + 1] = (uint8_t)(v >> 8);
    }
    fwrite(out, 4, (size_t)frames, g_wav);
    uint32_t was = g_wav_bytes / (AUDIO_RATE * 4);
    g_wav_bytes += (uint32_t)frames * 4;
    if (g_wav_bytes / (AUDIO_RATE * 4) != was) {
        wav_header();
        fflush(g_wav);
    }
}

void mix(float *out, int frames) {
    memset(out, 0, (size_t)frames * 2 * sizeof(float));
    adx_mix(out, frames);
    tsnd_mix(out, frames);
    voice_mix(out, frames);
    for (int i = 0; i < frames * 2; i++) out[i] = out[i] > 1.0f ? 1.0f : out[i] < -1.0f ? -1.0f : out[i];
    wav_write(out, frames);
    g_frames += (uint64_t)frames;
}

#ifdef HAVE_SDL2
void SDLCALL callback(void *, Uint8 *stream, int len) {
    float *out = (float *)stream;
    int frames = len / (int)(2 * sizeof(float));
    g_cb_count = SDL_GetPerformanceCounter();
    g_cb_frames = g_frames;
    const float v = settings.quiet_behind && !g_in_front ? 0.0f : static_cast<float>(settings.volume * settings.volume) / 10000.0f;
    while (frames > 0) {
        int n = frames < kMaxFrames ? frames : kMaxFrames;
        mix(out, n);
        if (v < 1.0f)
            for (int i = 0; i < n * 2; i++) out[i] *= v;
        out += n * 2;
        frames -= n;
    }
}
#endif

void close_all() {
#ifdef HAVE_SDL2
    if (g_dev) SDL_CloseAudioDevice(g_dev);         /* waits for the callback to end */
    g_dev = 0;
#endif
    if (g_wav) {
        wav_header();
        fclose(g_wav);
    }
    g_wav = nullptr;
}

bool live() {
#ifdef HAVE_SDL2
    return g_dev != 0;
#else
    return false;
#endif
}

}  // namespace

extern "C" void audio_init(int headless, const char *wav) {
    g_headless = headless != 0;
    if (wav) {
        g_wav = fopen(wav, "wb+");
        if (g_wav) wav_header();
        else log_error("audio: cannot write %s", wav);
    }
    atexit(close_all);
}

extern "C" void audio_open(void) {
#ifdef HAVE_SDL2
    static bool tried;
    if (g_headless || tried) return;
    tried = true;
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
        log_warn("audio: no sound (%s)", SDL_GetError());
        return;
    }
    SDL_AudioSpec want = {}, have = {};
    want.freq = AUDIO_RATE;
    want.format = AUDIO_F32SYS;
    want.channels = 2;
    want.samples = 512;
    want.callback = callback;
    SDL_AudioDeviceID dev = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);   /* SDL converts if the device wants something else */
    if (!dev) {
        log_warn("audio: no sound device (%s); the game runs without sound", SDL_GetError());
        return;
    }
    g_dev_frames = have.samples;
    g_cb_count = SDL_GetPerformanceCounter();
    g_cb_frames = g_frames;
    g_dev = dev;
    SDL_PauseAudioDevice(dev, 0);
    log_info("audio: %s, %d Hz, %d frames at a time", SDL_GetCurrentAudioDriver(), have.freq, have.samples);
#endif
}

extern "C" void audio_lock(void) {
#ifdef HAVE_SDL2
    if (g_dev) SDL_LockAudioDevice(g_dev);
#endif
}

extern "C" void audio_unlock(void) {
#ifdef HAVE_SDL2
    if (g_dev) SDL_UnlockAudioDevice(g_dev);
#endif
}

extern "C" void audio_pause(int on) {
#ifdef HAVE_SDL2
    if (g_dev) SDL_PauseAudioDevice(g_dev, on);
#else
    (void)on;
#endif
}

extern "C" void audio_in_front(int on) {
#ifdef HAVE_SDL2
    g_in_front = on != 0;
#else
    (void)on;
#endif
}

extern "C" void audio_vblank(void) {
    adx_server();
    if (live()) return;
    /* 48000 * 1001 / 60000 = 800.8 frames a v-blank */
    static uint64_t n;
    int frames = (int)((n + 1) * 8008 / 10 - n * 8008 / 10);
    n++;
    static float buf[kMaxFrames * 2];
    mix(buf, frames);
}

extern "C" double audio_clock_vblanks(void) {
#ifdef HAVE_SDL2
    if (g_dev) {
        SDL_LockAudioDevice(g_dev);
        double t = (double)g_cb_frames / AUDIO_RATE +
                   (double)(SDL_GetPerformanceCounter() - g_cb_count) / (double)SDL_GetPerformanceFrequency();
        double top = (double)(g_cb_frames + 4 * (uint64_t)g_dev_frames) / AUDIO_RATE;   /* a device that stopped asking */
        SDL_UnlockAudioDevice(g_dev);
        static double last;
        if (t > top) t = top;
        if (t < last) t = last;                     /* callbacks don't come evenly: never go back */
        last = t;
        return t * 60000.0 / 1001.0;
    }
#endif
    return (double)pc_vblank_count;
}

extern "C" uint64_t audio_frames(void) { return g_frames; }

extern "C" int audio_trace(void) {
    static int on = -1;
    if (on < 0) on = getenv("OUTBREAK_TRACE_SOUND") != nullptr;
    return on;
}
