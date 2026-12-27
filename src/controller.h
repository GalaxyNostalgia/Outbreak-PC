/* Controllers for the options window and settings.txt (pad.c). */
#ifndef CONTROLLER_H
#define CONTROLLER_H
#include <stdio.h>
#ifdef __cplusplus
extern "C" {
#endif
/* What a controller's button can do: the PS2 pad's sixteen, and two that take a PS2 player several buttons (keys.c does them). */
enum { PADDO_CIRCLE, PADDO_CROSS, PADDO_SQUARE, PADDO_TRIANGLE, PADDO_R1, PADDO_R2, PADDO_L1, PADDO_L2, PADDO_START, PADDO_SELECT, PADDO_R3, PADDO_L3,
       PADDO_UP, PADDO_DOWN, PADDO_LEFT, PADDO_RIGHT, PADDO_TURN, PADDO_SPECIAL, PADDO_COUNT };
/* The controller's own buttons: SDL's numbers, then the two triggers. */
enum { PADIN_LT = 21, PADIN_RT, PADIN_COUNT };

extern int pad_map[PADDO_COUNT];                /* which of its buttons does it; -1: none */
void pad_map_defaults(void);
void pad_map_bind(int what, int button);        /* the button leaves what it did before */
int pad_map_line(const char *name, size_t n, const char *value);       /* a line of settings.txt; 0: not one of these */
void pad_map_save(FILE *f);
const char *pad_button_name(int button);        /* as on the controller that is in use */

const char *pc_pad_name(void);                  /* NULL: none */
const char *pc_pad_unknown(void);               /* one that SDL has no mapping for, or NULL */
int pc_pad_is_sony(void);                       /* its buttons have PlayStation names */
void pad_stick(int x, int y, int dead, unsigned char out[2]);
int pc_pad_can_rumble(void);
void pc_pad_rumble_test(void);
void pc_pad_quiet(void);                        /* the motors stop until the game says something new */
#ifdef __cplusplus
}
#endif
#endif
