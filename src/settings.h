/* What the player chose in the options window (options.cpp), kept in settings.txt beside the program. */
#ifndef SETTINGS_H
#define SETTINGS_H
#include "pcport.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
    int software;       /* 1: the software renderer */
    int resolution;     /* 0: the window's, else the original's times this */
    int fullscreen;
    int volume;         /* 0-100: everything */
    int quiet_behind;   /* 1: silent while another window is in front */
    int confirm_a;      /* 1: the pad's lower button confirms (A, Cross) and the right one cancels; 0: as in Japan */
    int vibration;      /* 0-100: how strong the controller shakes (the game's own options switch it on and off) */
    int dead_zone;      /* 0-60 percent: how far a stick has to be pushed; 0: only the game's own */
    int text_size;      /* 100-150 percent: message lines and subtitles */
    int quick_keys;     /* 1: F5 makes a quicksave, F8 loads the newest */
    int pages_pause;    /* 1: the item page and the map stop the game (offline) */
    int original;       /* 1: the original game: none of the improvements */
    int improve[PC_IMPROVEMENTS];   /* 1: on (improve.c) */
} Settings;
extern Settings settings;
void settings_load(const char *path);
void settings_save(void);
#ifdef __cplusplus
}
#endif
#endif
