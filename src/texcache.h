/* Decoded-texture cache: GS textures (swizzled, palettized, 16-bit...) decoded once to RGBA8888.
 * They are found by what's in them: the game streams textures through the same bit of GS memory
 * every frame, and each comes back as it was. The rasterizer samples these; the graphics card
 * gets a copy of each. C++ inside (texcache.cpp), C interface here.
 */
#ifndef TEXCACHE_H
#define TEXCACHE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Everything a decoded texel depends on, besides GS memory. */
typedef struct {
    uint32_t tbp, tbw, psm, tw, th;     /* the texture (TEX0) */
    uint32_t cbp, cpsm, csa;            /* its CLUT, CSM1 (CSM2 textures aren't cached) */
    uint64_t texa;                      /* alpha expansion of 16/24-bit colours */
} TexKey;

/* Counts writes per 8 KiB page of GS memory (512 pages); the GS bumps it on every write. */
extern uint32_t g_tc_page_gen[512];

/* What the cache asks of gs.c: the CLUT's colours (for an indexed texture; returns how many), and
 * one texel's colour. */
typedef uint32_t (*TexClutFn)(void *ctx, uint32_t *out);
typedef uint32_t (*TexelFn)(void *ctx, uint32_t x, uint32_t y);

/* A decoded texture: tw * th texels, row by row. */
typedef struct TexImage {
    const uint32_t *texels;
    uint32_t w, h;
    uint32_t gpu;                       /* the graphics card's copy (gpu.cpp), 0: none */
} TexImage;

/* The decoded texture for key. NULL when it's too big to cache. Valid until the next tc_reset, or a
 * tc_get that called the renderer's finish and drop to make room. */
TexImage *tc_get(const TexKey *key, TexClutFn clut, TexelFn texel, void *ctx);

void tc_reset(void);
void tc_drop_gpu(void);                 /* forgets the graphics card's copies */

#ifdef __cplusplus
}
#endif

#endif
