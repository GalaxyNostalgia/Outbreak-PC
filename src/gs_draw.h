/* What the GS model's parts share: its memory, a primitive's drawing state, and the rasterizer
 * (gsraster.cpp). Registers and transfers are in gs.c. */
#ifndef GS_DRAW_H
#define GS_DRAW_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define GS_MEM_BYTES (4u * 1024 * 1024)
typedef union {
    uint8_t b[GS_MEM_BYTES];
    uint16_t h[GS_MEM_BYTES / 2];
    uint32_t w[GS_MEM_BYTES / 4];
} GsMem;
extern GsMem gs_mem;

enum {
    PSMCT32 = 0x00, PSMCT24 = 0x01, PSMCT16 = 0x02, PSMCT16S = 0x0A, PSMT8 = 0x13, PSMT4 = 0x14,
    PSMT8H = 0x1B, PSMT4HL = 0x24, PSMT4HH = 0x2C, PSMZ32 = 0x30, PSMZ24 = 0x31, PSMZ16 = 0x32,
    PSMZ16S = 0x3A,
};

/* A pixel's address is row part + column part: gs_xtab[layout][x] + gs_row(...), wrapped at the end
 * of memory. In units of the layout's pixels (words, halfwords, bytes, nibbles); in the 8- and 4-bit
 * layouts the column part depends on the row's class (0 or 1). */
enum { GS_L32, GS_L16, GS_L16S, GS_L8, GS_L4, GS_LAYOUTS };
extern uint32_t gs_xtab[GS_LAYOUTS][2][2048];
int gs_layout(uint32_t psm);
uint32_t gs_row(int layout, uint32_t bp, uint32_t bw, uint32_t y, int *cls);

typedef struct {
    int32_t x, y;               /* 12.4, window coordinates */
    uint32_t z;
    uint8_t r, g, b, a;
    float s, t, q;
    int32_t u, v;               /* 12.4 */
    uint8_t f;
} GsVertex;

typedef struct {
    uint32_t attr;              /* PRIM's attribute bits (IIP TME FGE ABE AA1 FST CTXT FIX) */
    /* frame */
    uint32_t fbp, fbw, fpsm, fbmsk;
    /* depth */
    uint32_t zbp, zpsm, zmsk;
    int zte, ztst;
    /* texture */
    int tme, fst, tfx, tcc;
    uint32_t tbp, tbw, tpsm, tw, th, cbp, cpsm, csm, csa;
    uint32_t wms, wmt, minu, maxu, minv, maxv;
    uint64_t tex1;
    int linear;                 /* bilinear filtering (TEX1) */
    const uint32_t *tex;        /* the texture decoded (texcache.h), or NULL: sample GS memory */
    /* fog, tests and blending */
    int fge;
    uint32_t fogcol;
    int ate, atst, aref, afail, date, datm, abe;
    uint32_t alpha;
    int fix, clamp, pabe, fba;
    /* the drawing area in window pixels, inclusive, and its offset */
    int32_t ofx, ofy, sx0, sy0, sx1, sy1;
    int fast;                   /* gsraster.cpp can draw with it */
} DrawState;

/* The rasterizer. Primitives are queued and drawn by all processors; gsr_flush finishes them
 * (before anything else reads or writes GS memory they touch: gsr_pending). */
int gsr_supports(const DrawState *d);
void gsr_state(const DrawState *d);     /* for the primitives that follow */
void gsr_triangle(const GsVertex *a, const GsVertex *b, const GsVertex *c);
void gsr_sprite(const GsVertex *a, const GsVertex *b);
int gsr_pending(uint32_t page);         /* queued primitives draw into this 8 KiB page */
void gsr_flush(void);

#ifdef __cplusplus
}
#endif

#endif
