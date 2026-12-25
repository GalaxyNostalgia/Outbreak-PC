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

/* Everything that reaches the GS model for some v-blanks, to a file: tools/dev/gsreplay draws it again. */
void gs_capture(const char *path, uint32_t vblanks);
void gs_capture_vblank(void);
void gs_load_memory(const void *p);                         /* 4 MiB */
void gs_write_registers(const uint64_t *r, uint32_t n);     /* pairs of value and register */

#ifdef __cplusplus
}
#endif

#endif
