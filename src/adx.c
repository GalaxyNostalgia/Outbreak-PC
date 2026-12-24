/* ADX sounds from the disc: see adx.h. The format is CRI's, long documented by others: a big-endian
 * header, then blocks of 18 bytes a channel (a 16-bit scale and 32 samples of 4 bits), predicted from
 * the last two samples with coefficients that follow from the sample rate and a cut-off frequency. */
#include "adx.h"
#include "log.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define RING 0x40000u           /* 256 KB: over four seconds of the largest streams */
#define BLOCK 18
#define FIRST_READ 0x10000u

static uint32_t be16(const uint8_t *p) { return (uint32_t)p[0] << 8 | p[1]; }
static uint32_t be32(const uint8_t *p) { return be16(p) << 16 | be16(p + 2); }

int adx_open(AdxFile *a, const IsoFile *file, uint32_t base, uint32_t size) {
    uint8_t h[0x3C] = {0};
    uint8_t *ring = a->ring;
    memset(a, 0, sizeof *a);
    a->ring = ring;
    if (iso_read(file, base, h, size < sizeof h ? size : sizeof h) < 0x14) return -1;
    if (h[0] != 0x80 || h[1] != 0 || h[4] != 3 || h[5] != BLOCK || h[6] != 4 || h[7] < 1 || h[7] > 2) return -1;
    uint32_t data = be16(h + 2) + 4;
    a->channels = h[7];
    a->rate = (int)be32(h + 8);
    a->total = (int32_t)be32(h + 12);
    if (a->rate < 4000 || a->rate > 96000 || a->total <= 0) return -1;
    const uint8_t *l = h[0x12] == 3 ? h + 0x18 : h + 0x24;       /* version 3 or 4; short headers have no loop */
    if (data >= (uint32_t)(l - h) + 0x14 + 6 && be32(l) == 1) {
        a->loop_start = (int32_t)be32(l + 4);
        a->loop_from = be32(l + 8);
        a->loop_end = (int32_t)be32(l + 12);
        a->loop_to = be32(l + 16);
        a->loops = a->loop_start < a->loop_end && a->loop_from < a->loop_to && a->loop_to <= size &&
                   (a->loop_to - a->loop_from) % (uint32_t)(BLOCK * a->channels) == 0;
        if (!a->loops) log_warn("adx: a loop that makes no sense is left out");
    }
    double z = cos(2.0 * 3.14159265358979323846 * be16(h + 16) / a->rate);
    double p = sqrt(2.0) - z, q = sqrt(2.0) - 1.0, c = (p - sqrt((p + q) * (p - q))) / q;
    a->coef[0] = (int)(c * 8192.0);              /* cut off, not rounded, as the original does */
    a->coef[1] = (int)(c * c * -4096.0);
    if (!a->ring) a->ring = malloc(RING);
    if (!a->ring) return -1;
    a->file = *file;
    a->base = base;
    a->size = size;
    a->pos = data;
    a->open = 1;
    adx_fill(a, FIRST_READ);
    return 0;
}

void adx_close(AdxFile *a) {
    free(a->ring);
    memset(a, 0, sizeof *a);
}

void adx_fill(AdxFile *a, uint32_t most) {
    if (!a->open) return;
    while (most && !a->at_end) {
        uint32_t used = a->head - a->tail, at = a->head % RING;
        uint32_t n = RING - used, end = a->loops ? a->loop_to : a->size;
        if (n > most) n = most;
        if (n > RING - at) n = RING - at;
        if (n > end - a->pos) n = end - a->pos;
        if (n) {
            int64_t got = iso_read(&a->file, a->base + a->pos, a->ring + at, n);
            if (got <= 0) {
                a->at_end = 1;
                return;
            }
            a->head += (uint32_t)got;
            a->pos += (uint32_t)got;
            most -= (uint32_t)got;
        }
        if (a->pos >= end) {
            if (a->loops) a->pos = a->loop_from;
            else a->at_end = 1;
        } else if (!n) {
            return;             /* the ring is full */
        }
    }
}

/* The next block of samples. 0: none (the end, or not read yet: then `ended` stays 0). */
static int block(AdxFile *a) {
    uint32_t need = (uint32_t)(BLOCK * a->channels);
    if (a->ended) return 0;
    if (a->sample >= a->total && !a->loops) {
        a->ended = 1;
        return 0;
    }
    if (a->head - a->tail < need) {
        if (a->at_end) a->ended = 1;
        return 0;
    }
    if (a->loops && a->sample == a->loop_start && !a->looped) memcpy(a->loop_hist, a->hist, sizeof a->hist);
    for (int ch = 0; ch < a->channels; ch++) {
        uint8_t b[BLOCK];
        for (int i = 0; i < BLOCK; i++) b[i] = a->ring[(a->tail + (uint32_t)i) % RING];
        a->tail += BLOCK;
        if (b[0] & 0x80) {      /* the mark after the last block */
            a->ended = 1;
            return 0;
        }
        int scale = (int)(be16(b) & 0x1FFF) + 1, h1 = a->hist[ch][0], h2 = a->hist[ch][1];
        for (int i = 0; i < 32; i++) {
            int d = i & 1 ? b[2 + i / 2] & 15 : b[2 + i / 2] >> 4;
            int s = (d - (d & 8) * 2) * scale + ((a->coef[0] * h1 + a->coef[1] * h2) >> 12);
            s = s > 32767 ? 32767 : s < -32768 ? -32768 : s;
            a->pcm[ch][i] = (int16_t)s;
            h2 = h1;
            h1 = s;
        }
        a->hist[ch][0] = h1;
        a->hist[ch][1] = h2;
    }
    a->ipcm = 0;
    a->npcm = 32;
    if (a->loops && a->sample + 32 >= a->loop_end) {
        a->npcm = a->loop_end - a->sample;
        a->sample = a->loop_start;
        a->looped = 1;
        memcpy(a->hist, a->loop_hist, sizeof a->hist);  /* the block there was made to follow those */
    } else {
        if (!a->loops && a->sample + 32 > a->total) a->npcm = a->total - a->sample;
        a->sample += 32;
    }
    return 1;
}

/* Moves the window one sample on. 0: no data. */
static int advance(AdxFile *a) {
    float s[2] = {0, 0};
    while (a->ipcm >= a->npcm)
        if (!block(a)) {
            if (!a->ended) return 0;
            if (++a->tail_out > 3) return 0;
            goto shift;
        }
    s[0] = a->pcm[0][a->ipcm] / 32768.0f;
    s[1] = a->channels == 2 ? a->pcm[1][a->ipcm] / 32768.0f : s[0];
    a->ipcm++;
shift:
    for (int c = 0; c < 2; c++) {
        a->win[c][0] = a->win[c][1];
        a->win[c][1] = a->win[c][2];
        a->win[c][2] = a->win[c][3];
        a->win[c][3] = s[c];
    }
    return 1;
}

static float between(const float *w, float t) {        /* Catmull-Rom through w[1] and w[2] */
    float a = 0.5f * (3.0f * (w[1] - w[2]) + w[3] - w[0]);
    float b = w[0] - 2.5f * w[1] + 2.0f * w[2] - 0.5f * w[3];
    float c = 0.5f * (w[2] - w[0]);
    return ((a * t + b) * t + c) * t + w[1];
}

int adx_render(AdxFile *a, float *out, int frames, float g0, float g1, int mono) {
    if (!a->open) return 0;
    double step = (double)a->rate / 48000.0;
    float g = g0, dg = frames > 0 ? (g1 - g0) / (float)frames : 0.0f;
    for (int i = 0; i < frames; i++, g += dg) {
        for (a->phase += step; a->phase >= 1.0; a->phase -= 1.0)
            if (!advance(a)) {
                if (a->ended) return i;
                a->starved += (uint32_t)(frames - i);
                a->phase -= step;
                return frames;                  /* silence until the disc has caught up */
            }
        float l = between(a->win[0], (float)a->phase), r = between(a->win[1], (float)a->phase);
        if (mono) l = r = 0.5f * (l + r);
        out[2 * i] += l * g;
        out[2 * i + 1] += r * g;
    }
    return frames;
}
