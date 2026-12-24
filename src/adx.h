#ifndef PC_ADX_H
#define PC_ADX_H

/* An ADX sound (CRI's 4-bit ADPCM, one or two channels) streamed from the disc.
 *
 * Split between two threads: adx_open() and adx_fill() read the disc and run on the game's thread;
 * adx_render() only decodes what they have read. Loops are laid out when reading: after the block the
 * loop ends in comes the one it starts in, so the decoder just goes on. */
#include "iso9660.h"

typedef struct AdxFile {
    int open;
    int channels, rate;
    int32_t total;              /* samples (a channel) */
    int loops;
    int32_t loop_start, loop_end;

    /* reading */
    IsoFile file;
    uint32_t base, size;        /* where it is in the disc file */
    uint32_t pos;               /* read up to here (from base) */
    uint32_t loop_from, loop_to; /* bytes: a loop's end goes back to its start */
    int at_end;                 /* nothing left to read */
    uint8_t *ring;
    uint32_t head, tail;        /* bytes written and read, in all */

    /* decoding */
    int coef[2];
    int hist[2][2], loop_hist[2][2];        /* the last two samples; what they were where the loop starts */
    int32_t sample;             /* the next one to be decoded */
    int looped;
    int16_t pcm[2][32];
    int npcm, ipcm;
    int ended;
    /* to 48 kHz: four samples a channel round the position */
    float win[2][4];
    double phase;
    int tail_out;               /* samples of silence put after the end, to let the last ones out */
    uint32_t starved;           /* frames that had no data (a disc too slow) */
} AdxFile;

int adx_open(AdxFile *a, const IsoFile *file, uint32_t base, uint32_t size);   /* 0 if it's an ADX sound */
void adx_close(AdxFile *a);
void adx_fill(AdxFile *a, uint32_t most);       /* read ahead, at most so many bytes */
/* Adds up to `frames` frames of 48 kHz stereo to out, the volume going from g0 to g1; returns how many
   there were (fewer only at the sound's end). `mono`: both channels on both sides. */
int adx_render(AdxFile *a, float *out, int frames, float g0, float g1, int mono);

#endif
