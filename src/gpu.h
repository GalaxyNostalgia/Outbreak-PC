/* The graphics card renderer (gpu.cpp): draws the GS's primitives with OpenGL 3.3, as a GsRenderer.
 * The window and its context are display.c's; a program without a window has its own (glcontext.c).
 */
#ifndef GPU_H
#define GPU_H

#include "gs.h"
#include "gs_draw.h"

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef void *(*GpuGetProc)(const char *name);

/* With the context current. 0, and a line in the log why, if this card or driver can't do it. */
int gpu_init(GpuGetProc get);
extern const GsRenderer gpu_renderer;

/* Pixels drawn for each of the original's, in both directions: 1 is the original's resolution. */
void gpu_set_scale(int scale);
int gpu_scale(void);
int gpu_max_scale(void);
/* With pictures between the game's steps (60 a second). They need every vertex's place a step ago: vu1_between (vif1.h). */
void gpu_set_between(int on);
/* Once a v-blank, before the picture is shown or read. */
void gpu_vblank(void);
void gpu_set_fine(int on);      /* movies enlarged with a sharper filter (1, the default) or straight between their pixels */

/* The picture on screen into the window (w * h pixels), in a TV's 4:3; with pixels (0xAARRGGBB, pw * ph)
 * that picture instead: what the software renderer drew. The caller swaps the buffers. */
void gpu_present(int w, int h, const uint32_t *pixels, int pw, int ph);
/* The picture on screen at the size it was drawn, as 0xAARRGGBB; 0 if there is none or no room for it. */
int gpu_read_display(uint32_t *out, int *w, int *h, size_t max);

/* What was drawn since the last call, for the log. */
typedef struct {
    uint32_t primitives, draws, textures, readbacks, loads, copies, between;
    double ms;                  /* the card's own time for the last frame it finished */
} GpuStats;
void gpu_stats(GpuStats *s);
const char *gpu_name(void);

/* A context without a window, for tests (Linux: EGL); 0 if there is none. */
int gl_headless_context(void);
void *gl_headless_proc(const char *name);

#ifdef __cplusplus
}
#endif

#endif
