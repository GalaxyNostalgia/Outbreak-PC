/* The text of the disc that is played: a disc patched with a translation has the same data with other
   text in the same places, so the parts of the program's data that aren't pointers can come from it. */
#ifndef DISCTEXT_H
#define DISCTEXT_H

#include <stdint.h>

typedef struct {
    const char *file;               /* on the disc */
    unsigned offset, size;          /* its data */
    uint32_t addr;                  /* where that is on a PS2 */
    char *data;                     /* the same in this program */
    const unsigned char *skip;      /* one bit per word: not as on the disc (a pointer) */
} PcDiscData;

extern const PcDiscData pc_disc_data[];     /* tools/gen_data.py; ends with file NULL */
extern int pc_translated;                   /* the disc has a translation */

/* Before anything of the game runs. 0, or -1 when the disc isn't the one this program was built from. */
int pc_disc_text(void);

#endif
