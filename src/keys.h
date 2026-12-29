/* The keyboard and mouse as the PS2 pad (keys.c). */
#ifndef KEYS_H
#define KEYS_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* a key: its USB number (SDL's scancodes), or one of the mouse's */
enum { KEY_MOUSE_LEFT = 256, KEY_MOUSE_RIGHT, KEY_MOUSE_MIDDLE, KEY_MOUSE_BACK, KEY_MOUSE_FORWARD, KEY_WHEEL_UP, KEY_WHEEL_DOWN,
       KEY_PAD_TURN, KEY_PAD_SPECIAL,   /* the controller's buttons for these (pad.c): not the player's to change as keys */
       KEY_COUNT };
void keys_load(const char *path);                       /* the file with the player's keys; written with ours when there is none */
int keys_number(const char *name);                      /* "Left Shift" -> 225; -1: no such key */
void keys_event(int key, int down, uint32_t vblank);
void keys_release_all(void);                            /* the window lost the keyboard */
int keys_read(uint32_t vblank, uint16_t *buttons, uint8_t stick[4]);    /* adds what is held; 0 when nothing is */
/* for the options window: the actions, and which keys do them */
int keys_talk(void);                                    /* the voice chat's key is held */
int keys_actions(void);
const char *keys_action(int a, const char **what, const char **group);
const char *keys_key_name(int key);
int keys_of(int a, int *list, int max);
void keys_bind(int a, int key);
void keys_unbind(int a, int key);
void keys_defaults(void);
void keys_save(void);
#ifdef __cplusplus
}
#endif
#endif
