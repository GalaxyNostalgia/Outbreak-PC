/* The keyboard and mouse as the PS2 pad (keys.c). */
#ifndef KEYS_H
#define KEYS_H
#include <stdint.h>
/* a key: its USB number (SDL's scancodes), or one of the mouse's */
enum { KEY_MOUSE_LEFT = 256, KEY_MOUSE_RIGHT, KEY_MOUSE_MIDDLE, KEY_MOUSE_BACK, KEY_MOUSE_FORWARD, KEY_WHEEL_UP, KEY_WHEEL_DOWN, KEY_COUNT };
void keys_load(const char *path);                       /* the file with the player's keys; written with ours when there is none */
int keys_number(const char *name);                      /* "Left Shift" -> 225; -1: no such key */
void keys_event(int key, int down, uint32_t vblank);
void keys_release_all(void);                            /* the window lost the keyboard */
int keys_read(uint32_t vblank, uint16_t *buttons, uint8_t stick[4]);    /* adds what is held; 0 when nothing is */
#endif
