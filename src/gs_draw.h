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
    int32_t x, y, z;            /* 12.4 */
    float s, t, q;
} GsBefore;

typedef struct {
    int32_t x, y;               /* 12.4, window coordinates */
    uint32_t z;
    uint8_t r, g, b, a;
    float s, t, q;
    int32_t u, v;               /* 12.4 */
    uint8_t f;
    GsBefore was;               /* its place one step of the game ago, for a picture between the two; the same as now if not known */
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
    struct TexImage *image;     /* the same in the cache */
    int target;                 /* the texture is a picture on the graphics card (GsRenderer.texture_is_target) */
    uint64_t texa;
    /* fog, tests and blending */
    int fge;
    uint32_t fogcol;
    int ate, atst, aref, afail, date, datm, abe;
    uint32_t alpha;
    int fix, clamp, pabe, fba;
    /* the drawing area in window pixels, inclusive, and its offset */
    int32_t ofx, ofy, sx0, sy0, sx1, sy1;
    int fast;                   /* the renderer in use can draw with it; if not, gs.c does, pixel by pixel */
} GsState;

/* Set while a packet is written whose vertices were somewhere else a step ago (vu1.cpp): one for each vertex, in their order. */
extern const GsBefore *gs_before;
/* Called when a picture is begun: another of the game's two frames is cleared. */
extern void (*gs_on_picture)(void);

/* What draws the primitives: the software rasterizer (gsraster.cpp) or the graphics card (gpu.cpp).
 * GS memory is what both share. A renderer may keep newer pictures than the memory holds; it says so
 * (pending) and writes them back when asked (flush, need). In the other direction it goes by
 * g_tc_page_gen (texcache.h): whoever writes to a page counts it up. So the two can be swapped at any
 * time, and anything one of them can't draw is done in memory instead. */
struct TexImage;
typedef struct {
    const char *name;
    int (*supports)(const GsState *d);
    void (*state)(const GsState *d);        /* for the primitives that follow */
    void (*triangle)(const GsVertex *a, const GsVertex *b, const GsVertex *c);
    void (*sprite)(const GsVertex *a, const GsVertex *b);
    void (*line)(const GsState *d, const GsVertex *a, const GsVertex *b);    /* NULL: gs.c draws them */
    int (*texture_is_target)(const GsState *d);     /* NULL: never */
    int (*pending)(uint32_t page);          /* this 8 KiB page isn't up to date in memory */
    void (*need)(uint32_t page);            /* it's read next: bring it up to date */
    void (*overwrite)(uint32_t page);       /* a transfer writes to it next */
    void (*flush)(void);                    /* bring all of memory up to date */
    void (*finish)(void);                   /* what's queued has been drawn (textures may go) */
    void (*drop)(struct TexImage *t);       /* the texture cache lets go of this one */
} GsRenderer;
extern const GsRenderer *gs_ren;
extern const GsRenderer gsr_software;
void gs_use_renderer(const GsRenderer *r);  /* from the next primitive on */

/* The software rasterizer. Primitives are queued and drawn by all processors; gsr_flush finishes them
 * (before anything else reads or writes GS memory they touch: gsr_pending). */
int gsr_supports(const GsState *d);
void gsr_state(const GsState *d);     /* for the primitives that follow */
void gsr_triangle(const GsVertex *a, const GsVertex *b, const GsVertex *c);
void gsr_sprite(const GsVertex *a, const GsVertex *b);
int gsr_pending(uint32_t page);         /* queued primitives draw into this 8 KiB page */
void gsr_flush(void);

#ifdef __cplusplus
}
#endif

#endif
