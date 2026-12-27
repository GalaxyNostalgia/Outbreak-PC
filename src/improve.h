/* The improvements' list, for the options window, the settings and the display (improve.c). */
#ifndef IMPROVE_H
#define IMPROVE_H
#include "pcport.h"             /* (decomp/include) which there are, and what the game calls */
#ifdef __cplusplus
extern "C" {
#endif
enum { IMPROVE_OURS, IMPROVE_OFFLINE };         /* online: nobody else can tell; or: off there */
typedef struct {
    const char *key;            /* in settings.txt */
    int online;
    const char *name, *what;    /* in the options window */
} Improvement;
extern const Improvement improvements[PC_IMPROVEMENTS];

int improve_hidden(void);       /* the picture is to be black now */
void improve_vblank(void);
int improve_shape(void);        /* GS_WHOLE, GS_WIDE or GS_BAND (gs.h) for what the game shows now */
#ifdef __cplusplus
}
#endif
#endif
