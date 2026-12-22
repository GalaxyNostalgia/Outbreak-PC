/* VIF1 and VU1's memory: where the game's 3D packets arrive (vif1.c), and the native versions of
 * its VU1 programs (vu1.cpp). */
#ifndef VIF1_H
#define VIF1_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef union {
    float f[4];
    uint32_t u[4];
    int32_t i[4];
} VuQword;

extern VuQword vu1_mem[1024];       /* VU1's data memory */

/* DMA data for VIF1: words, a code and its data may be split anywhere. */
void vif1_data(const uint32_t *p, uint32_t words);

/* A program was uploaded (its micro memory's hash and length in instructions). */
void vu1_program(uint64_t hash, uint32_t len);
/* Run it: from entry (-1: from where it stopped), with TOP and ITOP. */
void vu1_run(int entry, uint32_t top, uint32_t itop);
void vu1_report(void);              /* OUTBREAK_TRACE_VU: what ran */

#ifdef __cplusplus
}
#endif

#endif
