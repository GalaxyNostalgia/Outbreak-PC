/* A small model of the PS2's Graphics Synthesizer: 4 MiB of video memory with the GS's
 * own pixel layout, the drawing registers, and the GIF packets the game sends. What draws the
 * primitives is a GsRenderer (gs_draw.h): the processor or the graphics card.
 */
#ifndef GS_H
#define GS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void gs_reset(void);
/* Process a GIF packet (GIFtag + data) the game built in memory. Returns the bytes consumed. */
uint32_t gs_gif_packet(const void *packet);
/* GIF data as it comes from DMA (PATH2/PATH3): quadwords, packets may be split anywhere. */
void gs_gif_write(const void *data, uint32_t qwords);
/* Image data following a TRXDIR=0 transfer (GIF IMAGE mode). */
void gs_image_data(const void *src, uint32_t bytes);
/* Privileged display registers (what sceGsPutDispEnv writes). */
void gs_set_display(uint64_t pmode, uint64_t dispfb, uint64_t display);
/* The part of GS memory they show. */
typedef struct {
    uint32_t bp, bw, psm;
    int x, y, w, h;
} GsDisplay;
int gs_display_area(GsDisplay *d, int max_w, int max_h);
/* Copy the currently displayed picture as 0xAARRGGBB; returns 0 if nothing is displayed. */
int gs_read_display(uint32_t *out, int *w, int *h, int max_w, int max_h);

/* The shape of the pictures that are drawn from now on, for a renderer that can do more than the original's 4:3 (gpu.cpp):
 *   GS_WHOLE: the original's picture;
 *   GS_WIDE:  what the game sends beyond the left and right edge is shown too, up to ratio / 1000 times 4:3 wide; menus and
 *             text, which lie flat on the picture, keep their shape and stay in the middle;
 *   GS_BAND:  a film between black bars (rows 64 to 383 of 448): the bars are left away, the film fills the screen.
 * A picture gets its shape when it is begun (cleared), so one can't change in the middle. */
enum { GS_WHOLE, GS_WIDE, GS_BAND };
typedef struct { int32_t kind, ratio; } GsShape;
extern GsShape gs_shape;
void gs_set_shape(int kind, int ratio);

/* Everything that reaches the GS model for some v-blanks, to a file: tools/dev/gsreplay draws it again. */
void gs_capture(const char *path, uint32_t vblanks);
void gs_capture_vblank(void);
void gs_load_memory(const void *p);                         /* 4 MiB */
void gs_write_registers(const uint64_t *r, uint32_t n);     /* pairs of value and register */

#ifdef __cplusplus
}
#endif

#endif
