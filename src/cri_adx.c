/* CRI ADX for the PC port.
 *
 * On a PS2, CRI's library streams ADX sound from the disc on its own threads and keeps a file
 * system of "partitions": AFS archives whose table of contents is read once, so files inside
 * can be opened by number. Here the partitions are real: they read the AFS archives from the
 * user's disc image (iso9660.c). The streams (ADXT) are decoded by adx.c and mixed in audio.cpp.
 */
#include "adx.h"
#include "audio.h"
#include "cri.h"
#include "iso9660.h"
#include "log.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- file system set-up: nothing to do on PC, the disc image is already open ---- */

void ADXPS2_SetupThrd(void *tprm) {}
void ADXPS2_SetupHstFs(void *prm) { log_info("adx: host file system (not used on PC)"); }
void ADXPS2_SetupDvdFs(void *prm) { log_info("adx: DVD file system on the disc image"); }
/* The disc's file list (0flist.dir) speeds up file lookups on a PS2; the PC reads the ISO directory. */
void ADXPS2_LoadFileListHst(void *prm) {}
s32 ADXPS2_LoadFileListDvd(void *prm) { return 0; }
void func_0012C1E0(s32 mode) {}
void func_0012B360(void (*cb)(void), void *obj) {}

/* ---- partitions ---- */

#define MAX_PT 256

typedef struct {
    int loaded;
    IsoFile file;          /* the disc file the partition lives in */
    uint32_t base;         /* offset of its AFS archive inside that file */
    uint32_t count;
    uint32_t *offset;      /* per entry, relative to base */
    uint32_t *size;
} Partition;

static Partition g_pt[MAX_PT];

extern uint32_t pc_vblank_count;

static uint32_t le32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }

/* Read an AFS table of contents at `base` in `file` into partition `ptid`. */
static int load_afs(s32 ptid, const IsoFile *file, uint32_t base, const char *what) {
    uint8_t head[8];
    Partition *pt;

    if (ptid < 0 || ptid >= MAX_PT) {
        log_error("adx: partition id %d out of range", ptid);
        return -1;
    }
    pt = &g_pt[ptid];
    free(pt->offset);
    free(pt->size);
    memset(pt, 0, sizeof(*pt));
    if (iso_read(file, base, head, 8) != 8 || memcmp(head, "AFS", 4) != 0) {
        log_error("adx: %s is not an AFS archive", what);
        return -1;
    }
    pt->count = le32(head + 4);
    uint8_t *toc = malloc(pt->count * 8u + 1);
    pt->offset = malloc(pt->count * 4u + 1);
    pt->size = malloc(pt->count * 4u + 1);
    if (!toc || !pt->offset || !pt->size || iso_read(file, base + 8, toc, pt->count * 8) != (int64_t)pt->count * 8) {
        log_error("adx: cannot read the table of contents of %s", what);
        free(toc);
        return -1;
    }
    for (uint32_t i = 0; i < pt->count; i++) {
        pt->offset[i] = le32(toc + 8 * i);
        pt->size[i] = le32(toc + 8 * i + 4);
    }
    free(toc);
    pt->file = *file;
    pt->base = base;
    pt->loaded = 1;
    log_info("adx: partition %d: %s, %u files", ptid, what, pt->count);
    return 0;
}

void ADXF_LoadPartitionNw(s32 ptid, const char *fname, void *dir, void *ptinfo) {
    IsoFile f;
    if (iso_find(fname, &f) != 0) {
        log_error("adx: partition %d: %s isn't on the disc", ptid, fname);
        return;
    }
    load_afs(ptid, &f, 0, fname);
}

#ifdef VERSION_F2
/* The library's call without "Nw": File 2 opens the scenario's own archive (BIN/01.dat ... 05.dat) with it. */
s32 func_00128400(s32 ptid, s32 fname, s32 dir, s32 ptinfo) {
    ADXF_LoadPartitionNw(ptid, (const char *)(uintptr_t)fname, (void *)(uintptr_t)dir, (void *)(uintptr_t)ptinfo);
    return 0;
}
#endif

void ADXF_LoadPtFromAfsNw(s32 ptid, s32 afs_ptid, s32 fid, void *ptinfo) {
    char what[64];
    Partition *afs = afs_ptid >= 0 && afs_ptid < MAX_PT ? &g_pt[afs_ptid] : NULL;

    if (!afs || !afs->loaded || fid < 0 || (uint32_t)fid >= afs->count) {
        log_error("adx: partition %d: file %d of partition %d doesn't exist", ptid, fid, afs_ptid);
        return;
    }
    snprintf(what, sizeof what, "file %d of partition %d", fid, afs_ptid);
    load_afs(ptid, &afs->file, afs->base + afs->offset[fid], what);
}

/* ADXF_STAT_READEND: partitions load at once on PC */
s32 ADXF_GetPtStat(s32 ptid) { return 3; }

/* For the PC's own file access: where file `fid` of partition `ptid` is on the disc. */
int adx_partition_file(s32 ptid, s32 fid, IsoFile *disc_file, uint32_t *offset, uint32_t *size) {
    Partition *pt = ptid >= 0 && ptid < MAX_PT ? &g_pt[ptid] : NULL;
    if (!pt || !pt->loaded || fid < 0 || (uint32_t)fid >= pt->count) return -1;
    *disc_file = pt->file;
    *offset = pt->base + pt->offset[fid];
    *size = pt->size[fid];
    return 0;
}

int adx_partition_file(s32 ptid, s32 fid, IsoFile *disc_file, uint32_t *offset, uint32_t *size);

/* ---- ADXF: reading whole files (the game's overlays) ---- */

typedef struct {
    IsoFile file;
    uint32_t base;          /* where the file starts in the disc file (AFS archives hold many) */
    uint32_t size;
    s32 stat;
} AdxfHandle;

#define ADXF_STAT_READEND 3

ADXF ADXF_Open(const char *fname, void *atr) {
    AdxfHandle *h = calloc(1, sizeof(*h));
    if (!h) return NULL;
    if (iso_find(fname, &h->file) != 0) {
        log_error("adx: %s isn't on the disc", fname);
        free(h);
        return NULL;             /* the game retries until it opens */
    }
    h->size = h->file.size;
    return h;
}

/* File `fid` of partition `ptid` */
ADXF ADXF_OpenAfs(s32 ptid, s32 fid) {
    AdxfHandle *h = calloc(1, sizeof(*h));
    if (!h) return NULL;
    if (adx_partition_file(ptid, fid, &h->file, &h->base, &h->size) != 0) {
        log_error("adx: file %d of partition %d doesn't exist", fid, ptid);
        free(h);
        return NULL;
    }
    if (getenv("OUTBREAK_TRACE_FILES"))
        log_info("adxf: open file %d of partition %d: offset %u size %u", fid, ptid, h->base, h->size);
    return h;
}

void ADXF_Close(ADXF adxf) { free(adxf); }

s32 ADXF_GetFsizeSct(ADXF adxf) {
    AdxfHandle *h = adxf;
    return h ? (s32)((h->size + 2047) / 2048) : 0;
}

/* Reads at once; the game then waits for ADXF_STAT_READEND. */
s32 ADXF_ReadNw(ADXF adxf, s32 nsct, void *buf) {
    AdxfHandle *h = adxf;
    uint32_t want;
    int64_t n;
    if (!h) return -1;
    want = (uint32_t)nsct * 2048u;
    if (want > h->size) want = h->size;
    n = iso_read(&h->file, h->base, buf, want);
    if (n < 0) {
        log_error("adx: read error");
        return -1;
    }
    h->stat = ADXF_STAT_READEND;
    if (getenv("OUTBREAK_TRACE_FILES")) {
        log_info("adx: read %u bytes at offset 0x%llx of the disc file", (unsigned)want, (unsigned long long)h->base);
    }
    return (s32)((n + 2047) / 2048);
}

s32 ADXF_GetStat(ADXF adxf) { return adxf ? ((AdxfHandle *)adxf)->stat : 0; }

/* ---- ADXT: sound streams ----
 *
 * A handle plays one sound, or a queue of them without a gap between ("seamless"). What the game sees of
 * it is CRI's: preparing (2) until the first data is there, playing (3), ended (5). One told to wait stays
 * at 2, ready, until it is let go; a paused one counts as playing. Here the data is there at once, so a
 * stream is ready on the v-blank after its start.
 *
 * The sound's end is seen by the mixer, on the audio thread: whatever both sides use is changed under
 * audio_lock(). The files are only opened, read and closed on the game's thread (adx_server). */

enum { ADXT_STOP, ADXT_DECINFO, ADXT_PREP, ADXT_PLAYING, ADXT_DECEND, ADXT_PLAYEND };
#define MAX_QUEUE 16            /* as many as CRI's takes */
#define MAX_ADXT 8

typedef struct {
    int used;
    s32 stat;
    s32 vol;                    /* tenths of a decibel, 0 to -960 (silence) */
    float gain;                 /* what was mixed last: volumes slide */
    int fresh;                  /* the first sound after a start: no slide */
    s8 paused, wait, ready;
    struct { s32 ptid, fid; } queue[MAX_QUEUE];
    int nqueue, seamless, loop;
    AdxFile file[2];            /* the one that plays and the next */
    int cur;
    uint32_t starved_told;
    int told_end;               /* (the log) */
} AdxtHandle;

static AdxtHandle g_adxt[MAX_ADXT];
static int g_mono;              /* the sound option */

void ADXT_Init(void) { log_info("adx: ADXT_Init"); }
void ADXPS2_SetupVoice(s32 nStereo, s32 nMono) {}

ADXT ADXT_Create(s32 maxnch, void *work, s32 worksize) {
    for (int i = 0; i < MAX_ADXT; i++)
        if (!g_adxt[i].used) {
            g_adxt[i].used = 1;
            return &g_adxt[i];
        }
    log_error("adx: too many streams");
    return NULL;
}

static int open_file(AdxFile *a, s32 ptid, s32 fid) {
    IsoFile f;
    uint32_t base, size;
    a->open = 0;                /* (its ring is used again) */
    if (adx_partition_file(ptid, fid, &f, &base, &size) != 0 || adx_open(a, &f, base, size) != 0) {
        log_warn("adx: file %d of partition %d isn't a sound (v-blank %u)", fid, ptid, pc_vblank_count);
        return -1;
    }
    if (audio_trace())
        log_info("sound: stream file %d of partition %d: %d Hz, %d channel(s), %.2f s%s (v-blank %u, %.3f s)", fid, ptid, a->rate,
                 a->channels, (double)a->total / a->rate, a->loops ? ", loops" : "", pc_vblank_count, (double)audio_frames() / AUDIO_RATE);
    return 0;
}

/* Stops the handle (a queue is forgotten only when it was the one playing, as CRI does). */
static void stop(AdxtHandle *h) {
    if (audio_trace() && h->stat != ADXT_STOP) {
        const AdxFile *a = &h->file[h->cur];
        log_info("sound: stream %d stopped %s, %.2f of %.2f s played (v-blank %u)", (int)(h - g_adxt), h->stat == ADXT_PLAYEND ? "after its end" : "early",
                 a->rate ? (double)a->sample / a->rate : 0.0, a->rate ? (double)a->total / a->rate : 0.0, pc_vblank_count);
    }
    audio_lock();
    h->stat = ADXT_STOP;
    h->ready = 0;
    if (h->seamless) h->nqueue = 0;
    h->seamless = 0;
    h->file[0].open = h->file[1].open = 0;
    audio_unlock();
}

/* The queue's first sound into `a`; 0 if there was one that can be played. */
static int open_queued(AdxtHandle *h, AdxFile *a) {
    while (h->nqueue > 0) {
        s32 ptid = h->queue[0].ptid, fid = h->queue[0].fid;
        for (int i = 1; i < h->nqueue; i++) h->queue[i - 1] = h->queue[i];
        h->nqueue--;
        if (h->loop) {
            h->queue[h->nqueue].ptid = ptid;
            h->queue[h->nqueue].fid = fid;
            h->nqueue++;
        }
        if (open_file(a, ptid, fid) == 0) return 0;
        if (h->loop) return -1;
    }
    return -1;
}

static void begin(AdxtHandle *h, int ok) {
    audio_lock();
    h->cur = 0;
    h->fresh = 1;
    h->ready = 0;
    h->stat = ADXT_PREP;
    h->told_end = 0;
    if (!ok) {                  /* nothing to play: over at once, and nobody waits for it */
        h->stat = ADXT_PLAYEND;
        h->ready = 1;
    }
    audio_unlock();
}

void ADXT_StartAfs(ADXT adxt, s32 ptid, s32 fid) {
    AdxtHandle *h = adxt;
    if (!h) return;
    stop(h);
    begin(h, open_file(&h->file[0], ptid, fid) == 0);
}

/* One more file to play after the others (func_0012A4C0 starts them). */
void func_0012A3F8(ADXT adxt, s32 ptid, s32 fid) {
    AdxtHandle *h = adxt;
    if (!h || h->nqueue >= MAX_QUEUE) return;
    h->queue[h->nqueue].ptid = ptid;
    h->queue[h->nqueue].fid = fid;
    h->nqueue++;
}
s32 func_0012A630(ADXT adxt) { return adxt ? ((AdxtHandle *)adxt)->nqueue : -1; }
void func_0012A570(ADXT adxt, s32 loop) { if (adxt) ((AdxtHandle *)adxt)->loop = loop != 0; }

void func_0012A4C0(ADXT adxt) {
    AdxtHandle *h = adxt;
    if (!h) return;
    h->seamless = 0;            /* (the queue just filled is kept) */
    stop(h);
    h->seamless = 1;
    begin(h, open_queued(h, &h->file[0]) == 0);
}

void ADXT_Stop(ADXT adxt) { if (adxt) stop(adxt); }
void func_0012A628(ADXT adxt) { (void)adxt; }
s32 ADXT_GetStat(ADXT adxt) { return adxt ? ((AdxtHandle *)adxt)->stat : ADXT_STOP; }
void ADXT_SetOutVol(ADXT adxt, s32 vol) { if (adxt) ((AdxtHandle *)adxt)->vol = vol; }
void ADXT_Pause(ADXT adxt, s32 on) { if (adxt) ((AdxtHandle *)adxt)->paused = on != 0; }
void ADXT_SetWaitPlayStart(ADXT adxt, s32 flag) { if (adxt) ((AdxtHandle *)adxt)->wait = flag != 0; }
s32 ADXT_IsReadyPlayStart(ADXT adxt) { return adxt ? ((AdxtHandle *)adxt)->ready : -1; }
void func_00133168(s32 mono) { g_mono = mono != 0; }
/* How CRI's servers share their time and how far they read ahead: nothing to set here */
void ADXT_SetSvrFreq(ADXT adxt, s32 freq) {}
void ADXT_SetReloadSct(ADXT adxt, s32 sct) {}
void func_00132908(ADXT adxt, s32 n) {}

/* Once a v-blank, on the game's thread. */
void adx_server(void) {
    for (int i = 0; i < MAX_ADXT; i++) {
        AdxtHandle *h = &g_adxt[i];
        if (h->stat != ADXT_PREP && h->stat != ADXT_PLAYING && (h->stat != ADXT_PLAYEND || h->told_end)) continue;
        audio_lock();
        for (int k = 0; k < 2; k++) adx_fill(&h->file[k], 0x8000);
        if (h->seamless && h->nqueue && !h->file[!h->cur].open) open_queued(h, &h->file[!h->cur]);
        if (h->stat == ADXT_PREP) {
            h->ready = 1;
            if (!h->wait) h->stat = ADXT_PLAYING;
        }
        uint32_t starved = h->file[h->cur].starved;
        int over = h->stat == ADXT_PLAYEND && !h->told_end;
        h->told_end = h->stat == ADXT_PLAYEND;
        audio_unlock();
        if (over && audio_trace()) log_info("sound: stream %d ended (v-blank %u)", i, pc_vblank_count);
        if (starved != h->starved_told && starved)
            log_warn("adx: the disc was too slow, stream %d was silent for %u ms (v-blank %u)", i, starved / 48, pc_vblank_count);
        h->starved_told = starved;
    }
}

/* On the audio thread. */
void adx_mix(float *mix, int frames) {
    for (int i = 0; i < MAX_ADXT; i++) {
        AdxtHandle *h = &g_adxt[i];
        if (h->stat != ADXT_PLAYING || h->paused) continue;
        float to = h->vol <= -960 ? 0.0f : h->vol >= 0 ? 1.0f : powf(10.0f, (float)h->vol / 200.0f);
        float from = h->fresh ? to : h->gain;
        h->gain = to;
        h->fresh = 0;
        int done = 0;
        while (done < frames) {
            AdxFile *a = &h->file[h->cur];
            done += adx_render(a, mix + done * 2, frames - done, done ? to : from, to, g_mono);
            if (done >= frames) break;
            a->open = 0;
            if (!h->file[!h->cur].open) {
                if (h->seamless && h->nqueue) break;    /* one shorter than a v-blank: the next is opened in a moment */
                h->stat = ADXT_PLAYEND;
                break;
            }
            h->cur = !h->cur;
        }
    }
}

/* ---- the CRI v-blank wait the frame loop uses while the middleware runs ---- */

s32 sceGsSyncV(s32 mode);

/* On a PS2: lock the Sofdec server, wait for the v-blank with ADX's server running, unlock.
   Here the streams are served in every v-blank (audio_vblank). */
void func_0015F790(void) { sceGsSyncV(0); }
/* CRI: hold/release the disc for the game's own reads (nothing to share on PC) */
void func_0012BAB8(void) {}
void func_0012BAD0(void) {}
/* ADX servers the game runs once a frame and once a v-blank: audio_vblank does their work */
void func_0012BC38(void) {}
void func_0012BC20(s32 unused) {}

/* Sofdec (movies): sofdec.c */
