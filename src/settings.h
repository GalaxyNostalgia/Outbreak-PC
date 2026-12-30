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
    int third_person;   /* 1: the camera behind our character (thirdperson.c) */
    int camera_mouse, camera_stick;     /* percent: how fast they turn it */
    int camera_invert;  /* 1: up looks down */
    int camera_back;    /* percent: how far behind */
    int crosshair;      /* 0: none, 1: a dot, 2: a cross, 3: a circle, 4: a cross with a dot, 5: a circle with a dot */
    int crosshair_size; /* percent */
    int crosshair_colour;       /* options.cpp's list */
    int camera_height;  /* units (about centimetres) higher or lower than usual */
    int camera_side;    /* percent: how far beside him; 0: right behind him */
    int camera_left;    /* 1: over the left shoulder */
    int camera_zoom;    /* percent: how much nearer it comes when he aims; 0: not at all */
    int camera_lens;    /* degrees from the picture's bottom to its top */
    int crosshair_own;  /* colour 5: 0xRRGGBB */
    int crosshair_see;  /* percent: 100: nothing shows through it */
    int voice, voice_volume, voice_radio;       /* online: 1: voice chat; percent; 1: everybody is heard alike, wherever he is */
    int original;       /* 1: the original game: none of the improvements */
    int improve[PC_IMPROVEMENTS];   /* 1: on (improve.c) */
} Settings;
/* Playing online (lobby.cpp). */
typedef struct {
    char name[16], server[64];
    int id;             /* made up once: tells players of the same name apart */
    char password[33];  /* the server's, if it has one */
} OnlineSettings;
extern OnlineSettings online_settings;
extern Settings settings;
extern const Settings settings_normal;         /* as they are at the start */
void settings_load(const char *path);
void settings_save(void);
#ifdef __cplusplus
}
#endif
#endif
