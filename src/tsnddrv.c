/* The Tamsoft Sound Driver (TSNDDRV.IRX on the IOP), PC side: the game's sound effects.
 *
 * The game talks to it over two SIF RPC channels (decomp: sdr.c): number 0 takes a byte stream of
 * commands each frame (sounds, volumes, banks, reverb), number 1 answers state queries.
 *
 * Each of the 14 ports holds a bank: samples (synth.c) and up to 128 sounds, each a short sequence of
 * notes, controllers and waits. Sixteen sounds can play in a port at once, each on its own channel; the
 * sequences move on 240 times a second.
 */
#include "audio.h"
#include "common.h"
#include "iso9660.h"
#include "log.h"
#include "synth.h"

#include <stdlib.h>
#include <string.h>

#define TSND_DEV 0
#define TSND_GET 1

#define PORTS SYNTH_PORTS
#define SLOTS SYNTH_CHANNELS
#define TICK_FRAMES (AUDIO_RATE / 240)

extern uint32_t pc_vblank_count;

/* A sound being played, on the channel of its slot's number. */
typedef struct {
    int active, stop;
    int id, group;
    int excl_port, excl_group, excl_id;     /* a new sound with the same mark ends this one */
    int priority;
    uint32_t age, quiet;                    /* ticks since it began, since its last note */
    int wait;                               /* ticks */
    uint32_t at;                            /* in the port's sequences */
    int vol, pan, pitch, program;           /* what the game asked for */
    int seq_vol, seq_pan, seq_pitch;        /* what the sequence says */
    int set_vol, set_pan, set_pitch;        /* to be sent on */
} Slot;

typedef struct {
    uint8_t *seq;
    uint32_t size;
    int count;
} Sounds;

static Sounds g_sounds[PORTS];
static Slot g_slot[PORTS][SLOTS];
static int g_tick_left;
static int g_ready;

static int clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

static uint32_t seq_le32(const Sounds *s, uint32_t o) {
    return o + 4 <= s->size ? s->seq[o] | (uint32_t)s->seq[o + 1] << 8 | (uint32_t)s->seq[o + 2] << 16 | (uint32_t)s->seq[o + 3] << 24 : 0;
}

/* ---- requests ---- */

static void play(int mark, int port, int idm, int grm, int vol, int pan, int pitch, int program) {
    int id = idm & 0x7F, group = grm & 0x7F;
    if (port >= PORTS || !g_sounds[port].seq || id >= g_sounds[port].count) return;
    uint32_t e = seq_le32(&g_sounds[port], 16 + 4 * (uint32_t)id);
    int priority = (int)(e >> 24);
    Slot *slots = g_slot[port], *s = NULL;
    for (int i = SLOTS - 1; i >= 0 && !s; i--)
        if (!slots[i].active) s = &slots[i];
    if (!s) {                               /* all in use: the oldest of the least important */
        int p = priority ? priority - 1 : 0;
        uint32_t age = 0;
        for (int i = SLOTS - 1; i >= 0; i--)
            if (slots[i].priority <= p && slots[i].age > age) {
                s = &slots[i];
                age = s->age;
                p = s->priority;
            }
        if (!s) return;
        synth_silence(port, (int)(s - slots));
        s->active = 0;
    }
    for (int i = 0; i < SLOTS; i++) {
        Slot *o = &slots[i];
        if (!o->active) continue;
        if ((mark & 0x80 && o->excl_port) || (grm & 0x80 && o->excl_group && o->group == group) ||
            (idm & 0x80 && o->excl_id && o->id == id))
            o->stop = 1;
    }
    memset(s, 0, sizeof *s);
    s->active = 1;
    s->id = id;
    s->group = group;
    s->excl_port = mark >> 7;
    s->excl_group = grm >> 7;
    s->excl_id = idm >> 7;
    s->priority = priority;
    s->at = e & 0xFFFF;
    s->vol = vol;
    s->pan = pan;
    s->pitch = pitch;
    s->program = program;
    s->seq_vol = 127;
    s->seq_pan = 64;
    s->seq_pitch = 0x2000;
    s->set_vol = s->set_pan = s->set_pitch = 1;
}

static void change(int port, int id, int group, int vol, int pan, int pitch) {
    if (port >= PORTS) return;
    for (int i = 0; i < SLOTS; i++) {
        Slot *s = &g_slot[port][i];
        if (!s->active || s->id != (id & 0x7F) || s->group != (group & 0x7F)) continue;
        if (vol >= 0) s->vol = vol, s->set_vol = 1;
        if (pan >= 0) s->pan = pan, s->set_pan = 1;
        if (pitch >= 0) s->pitch = pitch, s->set_pitch = 1;
    }
}

static void cancel(int port, int id, int group) {
    if (port >= PORTS) return;
    for (int i = 0; i < SLOTS; i++) {
        Slot *s = &g_slot[port][i];
        if (s->active && s->id == (id & 0x7F) && s->group == (group & 0x7F)) s->stop = 1;
    }
}

/* Tells every sound of a port to stop (as cancel does). */
static void stop_port(int port) {
    if (port < 0 || port >= PORTS) return;
    for (int i = 0; i < SLOTS; i++) g_slot[port][i].stop = g_slot[port][i].active;
}

static void cut_port(int port) {
    for (int i = 0; i < SLOTS; i++) g_slot[port][i].active = 0;
    synth_silence(port, -1);
}

/* ---- sequences ---- */

static void send_vol(int port, int ch, Slot *s) { synth_volume(port, ch, clamp(s->seq_vol * s->vol / 127, 0, 127)); s->set_vol = 0; }
static void send_pan(int port, int ch, Slot *s) { synth_pan(port, ch, clamp(s->seq_pan + s->pan - 64, 0, 127)); s->set_pan = 0; }
static void send_pitch(int port, int ch, Slot *s) { synth_bend(port, ch, clamp(s->seq_pitch + s->pitch - 0x2000, 0, 0x3FFF)); s->set_pitch = 0; }

static void end(int port, int ch, Slot *s) {
    synth_silence(port, ch);
    s->active = 0;
}

/* One tick of a sound. `sounding`: its channel had voices before this tick. */
static void step(int port, int ch, Slot *s, int sounding) {
    const Sounds *b = &g_sounds[port];
#define BYTE(o) ((o) < b->size ? b->seq[o] : 0xFF)
    if (s->stop) {
        /* told to stop: one that waits for its notes to end goes on after the wait (and lets them go), any other is cut */
        if (BYTE(s->at) == 0xFE && BYTE(s->at + 1) == 0) {
            s->at += 2;
            s->stop = 0;
        } else {
            end(port, ch, s);
            return;
        }
    }
    s->age++;
    s->quiet++;
    if (s->wait) {
        s->wait--;
        goto done;
    }
    for (int n = 0; n < 256; n++) {
        uint32_t op = BYTE(s->at), a = BYTE(s->at + 1);
        if (s->at >= b->size) {
            end(port, ch, s);
            return;
        }
        if (op < 0x80) {                    /* a wait: long ones have a second byte */
            if (a & 0x80) {
                s->wait = (int)op * 4 + 3;
                s->at += 1;
            } else {
                s->wait = (int)(op + (a << 7));
                s->at += 2;
            }
            goto done;
        }
        if (op < 0xE0) {                    /* a note: velocity (0: let it go), an optional number before it */
            int note = (int)(op & 0x7F) + 12;
            s->at += 2;
            if (a & 0x80) {
                a = BYTE(s->at);
                s->at++;
            }
            s->quiet = 0;
            if (a) synth_note_on(port, ch, note, (int)(a & 0x7F));
            else synth_note_off(port, ch, note);
            continue;
        }
        switch (op) {
        case 0xE0: s->seq_vol = (int)a; send_vol(port, ch, s); s->at += 2; break;
        case 0xE1: s->seq_pan = (int)a; send_pan(port, ch, s); s->at += 2; break;
        case 0xE2: synth_program(port, ch, clamp((int)a + s->program, 0, 127)); s->at += 2; break;
        case 0xE3: s->seq_pitch = (int)(a | BYTE(s->at + 2) << 7); send_pitch(port, ch, s); s->at += 3; break;
        case 0xF8: s->at = a | (uint32_t)BYTE(s->at + 2) << 8; break;
        case 0xFD: s->priority = (int)a; s->at += 2; break;
        case 0xFE:
            if (a == 0) {                   /* wait until the notes have ended */
                if (sounding || s->quiet == 0) goto done;
                s->at += 2;
                break;
            }
            if (a == 0xFF) synth_all_notes_off(port, ch);
            else synth_silence(port, ch);
            s->active = 0;
            return;
        case 0xFF:                          /* the end, once it is silent */
            if (sounding || s->quiet == 0) goto done;
            end(port, ch, s);
            return;
        default: {                          /* controllers no bank of this game uses */
            static int told;
            if (!told) log_warn("sound driver: sequence code %02x isn't written yet (port %d, sound %d)", (unsigned)op, port, s->id);
            told = 1;
            end(port, ch, s);
            return;
        }
        }
    }
done:
    if (s->set_vol) send_vol(port, ch, s);
    if (s->set_pan) send_pan(port, ch, s);
    if (s->set_pitch) send_pitch(port, ch, s);
#undef BYTE
}

static void tick(void) {
    for (int p = 0; p < PORTS; p++)
        for (int c = 0; c < SLOTS; c++)
            if (g_slot[p][c].active) step(p, c, &g_slot[p][c], synth_sounding(p, c));
}

/* On the audio thread. */
void tsnd_mix(float *mix, int frames) {
    while (frames > 0) {
        if (g_tick_left == 0) {
            tick();
            g_tick_left = TICK_FRAMES;
        }
        int n = frames < g_tick_left ? frames : g_tick_left;
        synth_mix(mix, n);
        g_tick_left -= n;
        mix += n * 2;
        frames -= n;
    }
}

/* ---- the reverb's set-ups ----
 *
 * Nine of them, tables of 34 halfwords (what they set, then the chip's 32 registers) in Sony's sound library,
 * which the disc has among its modules. They are read from there: the first (a room) starts with the
 * filter distances 0x7D and 0x5B. */
#define SETUPS 9
static uint16_t g_setup[SETUPS][32];
static int g_setups;

static void read_setups(void) {
    static const uint8_t room[4] = {0x7D, 0, 0x5B, 0};
    IsoFile f;
    if (iso_find("IOP\\MODULES\\DRIVE.DAT", &f) != 0 || f.size > 0x400000) return;
    uint8_t *d = malloc(f.size);
    if (d && iso_read(&f, 0, d, f.size) == (int64_t)f.size)
        for (uint32_t i = 0; i + SETUPS * 68 <= f.size; i += 4)
            if (memcmp(d + i, room, 4) == 0) {
                for (int k = 0; k < SETUPS; k++) memcpy(g_setup[k], d + i + 68 * k, 64);
                g_setups = 1;
                break;
            }
    free(d);
    if (!g_setups) log_warn("sound driver: no reverb (its set-ups weren't found on the disc)");
}

/* ---- the command stream ---- */

static void init(void) {
    if (g_ready) return;
    g_ready = 1;
    read_setups();
    audio_lock();
    for (int p = 0; p < PORTS; p++) synth_port_volume(p, 0x100);
    audio_unlock();
}

/* Three blocks of the game's memory: sample header, samples, sequences. An address is a multiple of 16; its
   low four bits are the size's top ones. */
static void load(int bank, const u8 *p) {
    const uint8_t *at[3];
    uint32_t size[3];
    for (int i = 0; i < 3; i++, p += 6) {
        uint32_t a = (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
        size[i] = ((uint32_t)p[4] << 12 | (uint32_t)p[5] << 4) | (a & 15) << 20;
        at[i] = (const uint8_t *)(uintptr_t)(a & ~15u);
    }
    if (bank < 0 || bank >= PORTS) {
        log_warn("sound driver: there is no port for bank %d", bank);
        return;
    }
    audio_lock();
    cut_port(bank);
    Sounds *s = &g_sounds[bank];
    free(s->seq);
    s->seq = NULL;
    s->count = 0;
    int ok = synth_bank(bank, at[0], size[0], at[1], size[1]) == 0;
    if (size[2] >= 16 && (s->seq = malloc(size[2])) != NULL) {
        memcpy(s->seq, at[2], size[2]);
        s->size = size[2];
        s->count = s->seq[14] | s->seq[15] << 8;
    }
    audio_unlock();
    if (!ok) log_warn("sound driver: bank %d isn't a sample bank (v-blank %u)", bank, pc_vblank_count);
    if (audio_trace())
        log_info("sound: bank %d: %u + %u + %u bytes, %d sounds (v-blank %u)", bank, (unsigned)size[0], (unsigned)size[1], (unsigned)size[2], s->count, pc_vblank_count);
}

static void commands(const u8 *p, s32 size) {
    const u8 *e = p + size;
    init();
#define NEED(n) if (e - p < (n)) return
    while (p < e && *p != 0xFF) {
        int op = *p++;
        if (op < 0x10) {                    /* a sound: bits 0-2 say which of volume, pan and pitch follow */
            int more = (op & 1) + (op >> 1 & 1) + (op & 4 ? 2 : 0);
            NEED(4 + more);
            int port = p[0], id = p[1], group = p[2], vol = -1, pan = -1, pitch = -1;
            p += 3;
            if (op & 1) vol = *p++;
            if (op & 2) pan = *p++;
            if (op & 4) pitch = p[0] << 8 | p[1], p += 2;
            int program = *p++;
            if (audio_trace())
                log_info("sound: %s port %d sound %d group %d vol %d pan %d pitch %d program %d (v-blank %u, %.3f s)",
                         op == 8 ? "stop" : op & 8 ? "change" : "play", port & 0x7F, id & 0x7F, group, vol, pan, pitch, program, pc_vblank_count,
                         (double)audio_frames() / AUDIO_RATE);
            audio_lock();
            if (op == 8) cancel(port & 0x7F, id, group);
            else if (op & 8) change(port & 0x7F, id, group, vol, pan, pitch);
            else play(port & 0x80, port & 0x7F, id, group, vol < 0 ? 127 : vol, pan < 0 ? 64 : pan, pitch < 0 ? 0x2000 : pitch, program);
            audio_unlock();
            continue;
        }
        audio_lock();
        switch (op) {
        case 0x28:                          /* all sounds stop */
            for (int i = 0; i < PORTS; i++) stop_port(i);
            break;
        case 0x29:                          /* every port's volume */
            if (e - p >= 2)
                for (int i = 0; i < PORTS; i++) synth_port_volume(i, p[0] << 8 | p[1]);
            p += 2;
            break;
        case 0x40:
            for (int i = 0; i < PORTS; i++) stop_port(i);
            break;
        case 0x43:
            for (int i = 0; i < PORTS; i++) cut_port(i);
            break;
        case 0x41: synth_mute(*p++ != 0); break;
        case 0x42: synth_mono(*p++ == 0); break;
        case 0x44:                          /* reverb: core (bit 6, 7) and set-up, depth, delay, feedback */
            if (e - p >= 5 && p[0] & 0x80) {        /* the second core is the one heard */
                int mode = p[0] & 0x3F;
                synth_reverb(g_setups && mode >= 1 && mode <= SETUPS ? g_setup[mode - 1] : NULL, p[1] << 8 | p[2]);
            }
            p += 5;
            break;
        case 0x47: stop_port(*p++); break;
        case 0x48: case 0x49: p += 1; break;
        case 0x4A:                          /* a port is let go: nothing new plays until it has another bank */
            if (*p < PORTS) g_sounds[*p].count = 0;
            p += 1;
            break;
        case 0x4B: p += 2; break;           /* the chip's own volumes: the game never sets them */
        case 0x45: p += 3; break;
        case 0x4C:                          /* one port's volume */
            if (e - p >= 3) synth_port_volume(p[0], p[1] << 8 | p[2]);
            p += 3;
            break;
        case 0x4D:                          /* a bank: number, then its three blocks (0x4F in sdr.c's queue) */
            audio_unlock();
            NEED(20);
            load(p[0] << 8 | p[1], p + 2);
            p += 20;
            audio_lock();
            break;
        default:
            audio_unlock();
            log_warn("sound driver: command %02x isn't written yet (v-blank %u)", (unsigned)op, pc_vblank_count);
            return;                         /* its length isn't known: the rest of this frame's is lost */
        }
        audio_unlock();
    }
#undef NEED
}

/* Returns 1 if the call was for the sound driver */
int pc_tsnd_rpc(u32 rpc_id, u32 fno, const void *send, s32 ssize, void *recv, s32 rsize) {
    switch (rpc_id) {
    case TSND_DEV:
        if (send && ssize > 0) commands(send, ssize);
        return 1;
    case TSND_GET:
        if (recv && rsize >= 4) {
            memset(recv, 0, (size_t)rsize);     /* the game only asks if banks are still being loaded: never */
        }
        return 1;
    }
    return 0;
}
