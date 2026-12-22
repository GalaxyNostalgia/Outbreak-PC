/* Decoded-texture cache: GS textures (swizzled, palettized, 16-bit...) decoded once to RGBA8888.
 * They are found by what's in them: the game streams textures through the same bit of GS memory
 * every frame, and each comes back as it was. The rasterizer samples these; the native renderer
 * will upload them. C++ inside (texcache.cpp), C interface here.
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

/* The decoded texture for key (tw * th texels, row by row). NULL when it's too big to cache.
 * Valid until the next tc_reset, or a tc_get that called gsr_flush to make room. */
const uint32_t *tc_get(const TexKey *key, TexClutFn clut, TexelFn texel, void *ctx);

void tc_reset(void);

#ifdef __cplusplus
}
#endif

#endif
