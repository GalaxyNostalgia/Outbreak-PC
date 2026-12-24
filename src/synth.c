/* The sound effects' synthesizer: see synth.h.
 *
 * What it plays follows from three things documented elsewhere: Sony's bank format (programs made of
 * splits, made of sample sets, made of samples), the PS2's ADPCM (blocks of 16 bytes, 28 samples) and
 * its sound chip (envelopes, reverb). Volumes multiply, all of them linear. The game's banks use little
 * of the format: no LFOs, no cross-fades, nothing that follows velocity or key, so none of that is here
 * (a bank that asks for it says so in the log).
 */
#include "synth.h"
#include "log.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define VOICES 48
#define BLOCK_SAMPLES 28

typedef struct {
    uint8_t *head, *body;
    uint32_t head_size, body_size;
    uint32_t prog, sset, smpl, vagi;        /* chunks in the header, 0: none */
} Bank;

typedef struct {
    uint8_t program, volume, pan;
    uint16_t bend;
} Channel;

enum { ENV_OFF, ENV_ATTACK, ENV_DECAY, ENV_SUSTAIN, ENV_RELEASE, ENV_CUT };

typedef struct {
    int env;                    /* ENV_... */
    int port, ch, note;
    int priority;
    uint32_t age;
    /* where the sound is */
    const uint8_t *body;
    uint32_t size, at, loop;    /* bytes: the next block, where a repeat goes */
    int h1, h2;
    int16_t pcm[BLOCK_SAMPLES];
    int ipcm, last, over;       /* last: the block's end ends the sound */
    float win[4];
    float phase, step;
    /* envelope */
    int level;                  /* 0 to 0x7FFF */
    int wait;
    uint16_t adsr1, adsr2;
    /* how it was struck; the channel's and port's settings are looked up each time */
    int base;                   /* volume of program, split, sample and velocity, 0x3FFF at most */
    int pan;
    int tune;                   /* 1/128 of a semitone from the sample's own pitch */
    int bend_down, bend_up;
    float rate;
    int wet;
    float gl, gr;               /* gains now */
    int fresh;
} Voice;

static Bank g_bank[SYNTH_PORTS];
static Channel g_chan[SYNTH_PORTS][SYNTH_CHANNELS];
static int g_port_vol[SYNTH_PORTS];
static Voice g_voice[VOICES];
static uint32_t g_age;
static int g_muted, g_mono;
static float g_mute_gain = 1.0f;

static uint32_t le16(const uint8_t *p) { return p[0] | (uint32_t)p[1] << 8; }
static uint32_t le32(const uint8_t *p) { return le16(p) | le16(p + 2) << 16; }
static int s8at(const uint8_t *p) { return (int8_t)*p; }

/* ---- banks ---- */

/* Entry i of a chunk (16 bytes: names, size, last entry; then the entries' offsets), at least `need` bytes. */
static const uint8_t *entry(const Bank *b, uint32_t chunk, uint32_t i, uint32_t need) {
    if (!chunk || chunk + 16 > b->head_size || i > le32(b->head + chunk + 12)) return NULL;
    uint32_t o = chunk + 16 + 4 * i;
    if (o + 4 > b->head_size || le32(b->head + o) == 0xFFFFFFFFu) return NULL;
    o = chunk + le32(b->head + o);
    return o < b->head_size && need <= b->head_size - o ? b->head + o : NULL;
}

static uint32_t chunk_at(const Bank *b, uint32_t field) {
    uint32_t o = le32(b->head + 0x10 + field);
    return o == 0xFFFFFFFFu || o + 16 > b->head_size ? 0 : o;
}

int synth_bank(int port, const uint8_t *head, uint32_t head_size, const uint8_t *body, uint32_t body_size) {
    if (port < 0 || port >= SYNTH_PORTS) return -1;
    Bank *b = &g_bank[port];
    for (int i = 0; i < VOICES; i++)
        if (g_voice[i].env && g_voice[i].port == port) g_voice[i].env = ENV_OFF;
    free(b->head);
    free(b->body);
    memset(b, 0, sizeof *b);
    for (int c = 0; c < SYNTH_CHANNELS; c++) g_chan[port][c] = (Channel){0, 127, 64, 0x2000};
    if (head_size < 0x40 || memcmp(head, "IECS", 4) != 0 || memcmp(head + 0x10, "IECSdaeH", 8) != 0) return -1;
    b->head = malloc(head_size);
    b->body = malloc(body_size + 16);
    if (!b->head || !b->body) return -1;
    memcpy(b->head, head, head_size);
    memcpy(b->body, body, body_size);
    b->head_size = head_size;
    b->body_size = body_size;
    b->prog = chunk_at(b, 0x14);
    b->sset = chunk_at(b, 0x18);
    b->smpl = chunk_at(b, 0x1C);
    b->vagi = chunk_at(b, 0x20);
    return 0;
}

/* ---- notes ---- */

static Voice *free_voice(int priority) {
    Voice *v = NULL;
    for (int i = 0; i < VOICES; i++) {
        Voice *w = &g_voice[i];
        if (!w->env) return w;
        if (w->priority > priority) continue;
        if (!v || w->priority < v->priority || (w->priority == v->priority && w->age < v->age)) v = w;
    }
    return v;
}

static int unusual(const uint8_t *split, const uint8_t *smp) {
    return split[10] || split[12] || split[14] || smp[5] || smp[8] || smp[22] || smp[24] || smp[26] || smp[28] || smp[30] || smp[40];
}

static void strike(int port, int ch, int note, int velocity, const uint8_t *prog, const uint8_t *split, const uint8_t *smp) {
    const Bank *b = &g_bank[port];
    const uint8_t *vag = entry(b, b->vagi, le16(smp), 8);
    if (!vag || le32(vag) >= b->body_size) return;
    Voice *v = free_voice(smp[15]);
    if (!v) return;
    if (unusual(split, smp)) {
        static int told;
        if (!told) log_warn("synth: port %d's bank uses something that isn't written yet", port);
        told = 1;
    }
    memset(v, 0, sizeof *v);
    v->env = ENV_ATTACK;
    v->port = port;
    v->ch = ch;
    v->note = note;
    v->priority = smp[15];
    v->age = ++g_age;
    v->body = b->body;
    v->size = b->body_size;
    v->at = v->loop = le32(vag);
    v->ipcm = BLOCK_SAMPLES;
    v->rate = (float)le16(vag + 4) / 48000.0f;
    v->adsr1 = (uint16_t)le16(smp + 18);
    v->adsr2 = (uint16_t)le16(smp + 20);
    v->base = (int)((float)prog[6] * split[16] * smp[16] * ((float)velocity * 128.0f / 127.0f) / 16384.0f);
    v->pan = prog[7] + split[17] + smp[13] - 128;
    v->tune = (note + s8at(prog + 8) + s8at(split + 18) - smp[11]) * 128 + s8at(prog + 9) + s8at(split + 19) + s8at(smp + 12);
    v->bend_down = (int)le16(split + 6);
    v->bend_up = (int)le16(split + 8);
    v->wet = (smp[41] & 0x0C) != 0;
    v->fresh = 1;
}

void synth_note_on(int port, int ch, int note, int velocity) {
    const Bank *b = &g_bank[port];
    if (velocity <= 0) {
        synth_note_off(port, ch, note);
        return;
    }
    if (!b->head) return;
    const uint8_t *prog = entry(b, b->prog, g_chan[port][ch].program, 36);
    if (!prog) return;
    uint32_t at = (uint32_t)(prog - b->head) + le32(prog);
    for (int i = 0; i < prog[4]; i++, at += prog[5]) {
        if (at + 20 > b->head_size) return;
        const uint8_t *split = b->head + at;
        if (note < (split[2] & 0x7F) || note > (split[4] & 0x7F)) continue;
        const uint8_t *set = entry(b, b->sset, le16(split), 4);
        if (!set || velocity < set[1] || velocity > set[2]) continue;
        for (int k = 0; k < set[3] && (uint32_t)(set - b->head) + 6 + 2 * (uint32_t)k <= b->head_size; k++) {
            const uint8_t *smp = entry(b, b->smpl, le16(set + 4 + 2 * k), 42);
            if (smp && velocity >= (smp[2] & 0x7F) && velocity <= (smp[4] & 0x7F)) strike(port, ch, note, velocity, prog, split, smp);
        }
    }
}

void synth_note_off(int port, int ch, int note) {
    for (int i = 0; i < VOICES; i++) {
        Voice *v = &g_voice[i];
        if (v->env && v->env < ENV_RELEASE && v->port == port && v->ch == ch && v->note == note) {
            v->env = ENV_RELEASE;
            v->wait = 0;
        }
    }
}

void synth_all_notes_off(int port, int ch) {
    for (int i = 0; i < VOICES; i++) {
        Voice *v = &g_voice[i];
        if (v->env && v->env < ENV_RELEASE && v->port == port && v->ch == ch) {
            v->env = ENV_RELEASE;
            v->wait = 0;
        }
    }
}

void synth_silence(int port, int ch) {
    for (int i = 0; i < VOICES; i++) {
        Voice *v = &g_voice[i];
        if (v->env && v->port == port && (ch < 0 || v->ch == ch)) v->env = ENV_CUT;
    }
}

int synth_sounding(int port, int ch) {
    int n = 0;
    for (int i = 0; i < VOICES; i++) n += g_voice[i].env && g_voice[i].port == port && g_voice[i].ch == ch;
    return n;
}

void synth_program(int port, int ch, int program) { g_chan[port][ch].program = (uint8_t)program; }
void synth_volume(int port, int ch, int vol) { g_chan[port][ch].volume = (uint8_t)vol; }
void synth_pan(int port, int ch, int pan) { g_chan[port][ch].pan = (uint8_t)pan; }
void synth_bend(int port, int ch, int bend) { g_chan[port][ch].bend = (uint16_t)bend; }
void synth_port_volume(int port, int vol) { if (port >= 0 && port < SYNTH_PORTS) g_port_vol[port] = vol; }
void synth_mute(int on) { g_muted = on; }
void synth_mono(int on) { g_mono = on; }

/* ---- a voice's sound ---- */

/* The next block. The flags in its second byte: 1 the last one, 2 (with 1) go back to the repeat point,
   4 this is the repeat point. */
static int voice_block(Voice *v) {
    static const int f1[5] = {0, 60, 115, 98, 122}, f2[5] = {0, 0, -52, -55, -60};
    if (v->last || v->at + 16 > v->size) return 0;
    const uint8_t *p = v->body + v->at;
    int shift = p[0] & 15, filter = p[0] >> 4, flags = p[1];
    if (filter > 4) filter = 0;
    if (shift > 12) shift = 9;
    if (flags & 4) v->loop = v->at;
    for (int i = 0; i < BLOCK_SAMPLES; i++) {
        int d = i & 1 ? p[2 + i / 2] >> 4 : p[2 + i / 2] & 15;
        int s = ((int16_t)(d << 12) >> shift) + ((f1[filter] * v->h1 + f2[filter] * v->h2 + 32) >> 6);
        s = s > 32767 ? 32767 : s < -32768 ? -32768 : s;
        v->pcm[i] = (int16_t)s;
        v->h2 = v->h1;
        v->h1 = s;
    }
    v->ipcm = 0;
    v->at += 16;
    if (flags & 1) {
        if (flags & 2) v->at = v->loop;
        else v->last = 1;
    }
    return 1;
}

/* One step of the envelope: rate 0 (fastest) to 0x7F (never). */
static void env_step(Voice *v, int rate, int down, int exponential) {
    int shift = rate >> 2, step = down ? -8 + (rate & 3) : 7 - (rate & 3);
    int cycles = 1 << (shift > 11 ? shift - 11 : 0);
    if (shift < 11) step *= 1 << (11 - shift);
    if (exponential && !down && v->level > 0x6000) cycles *= 4;
    if (exponential && down) step = (step * v->level) >> 15;
    if (rate == 0x7F) return;
    if (++v->wait < cycles) return;
    v->wait = 0;
    v->level += step;
    if (v->level > 0x7FFF) v->level = 0x7FFF;
    if (v->level < 0) v->level = 0;
}

static void envelope(Voice *v) {
    int hold = ((v->adsr1 & 15) + 1) * 0x800;
    switch (v->env) {
    case ENV_ATTACK:
        env_step(v, (v->adsr1 >> 8) & 0x7F, 0, v->adsr1 >> 15);
        if (v->level >= 0x7FFF) v->env = ENV_DECAY, v->wait = 0;
        break;
    case ENV_DECAY:
        if (v->level > hold) env_step(v, ((v->adsr1 >> 4) & 15) << 2, 1, 1);
        if (v->level <= hold || hold >= 0x7FFF) v->env = ENV_SUSTAIN, v->wait = 0;
        break;
    case ENV_SUSTAIN:
        env_step(v, (v->adsr2 >> 6) & 0x7F, (v->adsr2 >> 14) & 1, v->adsr2 >> 15);
        break;
    case ENV_RELEASE:
        env_step(v, (v->adsr2 & 31) << 2, 1, (v->adsr2 >> 5) & 1);
        if (v->level <= 0) v->env = ENV_OFF;
        break;
    case ENV_CUT:               /* silence within 64 samples: no click */
        v->level -= 0x200;
        if (v->level <= 0) v->env = ENV_OFF;
        break;
    }
}

/* Volume left and right and the pitch, as the channel stands now. */
static void targets(Voice *v, float *l, float *r) {
    const Channel *c = &g_chan[v->port][v->ch];
    int cv = c->volume * 128 / 127, pan = v->pan + c->pan - 128;
    int pl = 128, pr = 128;
    if (!g_mono) {
        if (pan > 0) pl = pan >= 63 ? 0 : (63 - pan) * 128 / 63;
        if (pan < 0) pr = pan <= -63 ? 0 : (pan + 63) * 128 / 63;
    }
    float g = (float)v->base * (float)cv / 128.0f * (float)g_port_vol[v->port] / 256.0f;
    float gl = g * (float)pl / 128.0f, gr = g * (float)pr / 128.0f;
    *l = (gl > 16383.0f ? 16383.0f : gl) / 16384.0f;
    *r = (gr > 16383.0f ? 16383.0f : gr) / 16384.0f;
    int bend = (int)c->bend - 0x2000;
    float t = (float)v->tune + (float)bend * (float)(bend < 0 ? v->bend_down : v->bend_up) / 8192.0f;
    v->step = v->rate * exp2f(t / (12.0f * 128.0f));
    if (v->step > 4.0f) v->step = 4.0f;
}

/* The chip smooths between samples with a bell curve over four of them; a cubic B-spline is very nearly it. */
static float smooth(const float *w, float t) {
    float u = 1.0f - t, t2 = t * t, t3 = t2 * t;
    return (u * u * u * w[0] + (3.0f * t3 - 6.0f * t2 + 4.0f) * w[1] + (-3.0f * t3 + 3.0f * t2 + 3.0f * t + 1.0f) * w[2] + t3 * w[3]) / 6.0f;
}

static void voice_mix(Voice *v, float *dry, float *wet, int frames) {
    float l, r;
    targets(v, &l, &r);
    if (v->fresh) v->gl = l, v->gr = r, v->fresh = 0;
    float dl = (l - v->gl) / (float)frames, dr = (r - v->gr) / (float)frames;
    for (int i = 0; i < frames && v->env; i++) {
        for (v->phase += v->step; v->phase >= 1.0f; v->phase -= 1.0f) {
            float s = 0.0f;
            if (v->ipcm >= BLOCK_SAMPLES && !v->over && !voice_block(v)) v->over = 1;
            if (!v->over) s = v->pcm[v->ipcm++] / 32768.0f;
            else if (++v->over > 4) {           /* the last sample is out */
                v->env = ENV_OFF;
                return;
            }
            v->win[0] = v->win[1];
            v->win[1] = v->win[2];
            v->win[2] = v->win[3];
            v->win[3] = s;
        }
        envelope(v);
        float s = smooth(v->win, v->phase) * (float)v->level / 32767.0f;
        v->gl += dl;
        v->gr += dr;
        dry[2 * i] += s * v->gl;
        dry[2 * i + 1] += s * v->gr;
        if (v->wet) {
            wet[2 * i] += s * v->gl;
            wet[2 * i + 1] += s * v->gr;
        }
    }
}

/* ---- the reverb ----
 *
 * The chip's, as described for the PlayStation: at half the rate, each side goes through a wall
 * reflection to its own side and one to the other, four taps, and two all-pass filters, all in one ring
 * of memory. The registers' order is that of the set-ups in Sony's library. */
enum {
    dAPF1, dAPF2, vIIR, vCOMB1, vCOMB2, vCOMB3, vCOMB4, vWALL, vAPF1, vAPF2, mLSAME, mRSAME, mLCOMB1, mRCOMB1, mLCOMB2, mRCOMB2,
    dLSAME, dRSAME, mLDIFF, mRDIFF, mLCOMB3, mRCOMB3, mLCOMB4, mRCOMB4, dLDIFF, dRDIFF, mLAPF1, mRAPF1, mLAPF2, mRAPF2, vLIN, vRIN
};
#define REV_SIZE 0x20000u       /* samples; a power of two larger than any set-up uses */
static struct {
    int on;
    uint16_t reg[32];
    uint32_t off[32];
    float vol[32];
    float gain, gain_now;
    float *ram;
    uint32_t pos;
    float in[2], out[2], prev[2];
    int odd;
} g_rev;

void synth_reverb(const uint16_t *regs, int depth) {
    g_rev.gain = (float)(int16_t)depth / 32768.0f;
    if (!regs) {
        g_rev.on = 0;
        return;
    }
    if (g_rev.on && memcmp(g_rev.reg, regs, sizeof g_rev.reg) == 0) return;     /* only as loud as asked now */
    if (!g_rev.ram) g_rev.ram = malloc(REV_SIZE * sizeof(float));
    if (!g_rev.ram) return;
    memset(g_rev.ram, 0, REV_SIZE * sizeof(float));
    memcpy(g_rev.reg, regs, sizeof g_rev.reg);
    for (int i = 0; i < 32; i++) {
        g_rev.off[i] = (uint32_t)regs[i] * 4;           /* distances are in units of four samples */
        g_rev.vol[i] = (float)(int16_t)regs[i] / 32768.0f;
    }
    g_rev.on = 1;
}

static float *rev_at(uint32_t o) { return &g_rev.ram[(g_rev.pos + o) & (REV_SIZE - 1)]; }
static float clip(float x) { return x > 1.0f ? 1.0f : x < -1.0f ? -1.0f : x; }

static void rev_wall(float in, int to, int from) {
    float before = *rev_at(g_rev.off[to] - 1);
    *rev_at(g_rev.off[to]) = clip((in + *rev_at(g_rev.off[from]) * g_rev.vol[vWALL] - before) * g_rev.vol[vIIR] + before);
}

static float rev_pass(float x, int m, int d, int vol) {
    float *old = rev_at(g_rev.off[m] - g_rev.off[d]), g = g_rev.vol[vol];
    x = clip(x - g * *old);
    float o = *old;
    *rev_at(g_rev.off[m]) = x;
    return clip(x * g + o);
}

static void rev_step(void) {
    const float *v = g_rev.vol;
    const uint32_t *o = g_rev.off;
    float l = g_rev.in[0] * v[vLIN], r = g_rev.in[1] * v[vRIN];
    rev_wall(l, mLSAME, dLSAME);
    rev_wall(r, mRSAME, dRSAME);
    rev_wall(l, mLDIFF, dRDIFF);
    rev_wall(r, mRDIFF, dLDIFF);
    l = v[vCOMB1] * *rev_at(o[mLCOMB1]) + v[vCOMB2] * *rev_at(o[mLCOMB2]) + v[vCOMB3] * *rev_at(o[mLCOMB3]) + v[vCOMB4] * *rev_at(o[mLCOMB4]);
    r = v[vCOMB1] * *rev_at(o[mRCOMB1]) + v[vCOMB2] * *rev_at(o[mRCOMB2]) + v[vCOMB3] * *rev_at(o[mRCOMB3]) + v[vCOMB4] * *rev_at(o[mRCOMB4]);
    l = rev_pass(l, mLAPF1, dAPF1, vAPF1);
    r = rev_pass(r, mRAPF1, dAPF1, vAPF1);
    l = rev_pass(l, mLAPF2, dAPF2, vAPF2);
    r = rev_pass(r, mRAPF2, dAPF2, vAPF2);
    g_rev.prev[0] = g_rev.out[0];
    g_rev.prev[1] = g_rev.out[1];
    g_rev.out[0] = l;
    g_rev.out[1] = r;
    g_rev.pos++;
}

static void reverb_mix(const float *wet, float *mix, int frames) {
    if (!g_rev.on) return;
    float dg = (g_rev.gain - g_rev.gain_now) / (float)frames;
    for (int i = 0; i < frames; i++) {
        float t = g_rev.odd ? 0.5f : 0.0f;
        g_rev.gain_now += dg;
        for (int c = 0; c < 2; c++) {
            mix[2 * i + c] += (g_rev.prev[c] + (g_rev.out[c] - g_rev.prev[c]) * t) * g_rev.gain_now;
            g_rev.in[c] = g_rev.odd ? 0.5f * (g_rev.in[c] + wet[2 * i + c]) : wet[2 * i + c];
        }
        if (g_rev.odd) rev_step();
        g_rev.odd ^= 1;
    }
}

/* ---- all of it ---- */

#define MOST 256

void synth_mix(float *mix, int frames) {
    float dry[MOST * 2], wet[MOST * 2];
    while (frames > 0) {
        int n = frames < MOST ? frames : MOST;
        memset(dry, 0, (size_t)n * 2 * sizeof(float));
        memset(wet, 0, (size_t)n * 2 * sizeof(float));
        for (int i = 0; i < VOICES; i++)
            if (g_voice[i].env) voice_mix(&g_voice[i], dry, wet, n);
        reverb_mix(wet, dry, n);
        float to = g_muted ? 0.0f : 1.0f, d = (to - g_mute_gain) / (float)n;
        for (int i = 0; i < n; i++) {
            g_mute_gain += d;
            mix[2 * i] += clip(dry[2 * i]) * g_mute_gain;
            mix[2 * i + 1] += clip(dry[2 * i + 1]) * g_mute_gain;
        }
        g_mute_gain = to;
        mix += n * 2;
        frames -= n;
    }
}
