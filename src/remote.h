/* A developer's remote control (Linux test builds, cmake -DOUTBREAK_REMOTE=ON): see remote.c. */
#ifndef REMOTE_H
#define REMOTE_H
#include <stdint.h>
extern int pc_skip_draw;                /* nothing is drawn (quicker; the game doesn't notice) */
#ifdef OUTBREAK_REMOTE
extern uint16_t pc_remote_buttons;
extern uint8_t pc_remote_stick[4];
void remote_init(const char *path);
void remote_vblank(void);               /* after each v-blank: waits here for the next command */
#endif
#endif
