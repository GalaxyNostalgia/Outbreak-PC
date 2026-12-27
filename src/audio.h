#ifndef PC_AUDIO_H
#define PC_AUDIO_H

/* Sound output: one mixer at 48 kHz stereo for everything (audio.cpp).
 *
 * With a sound device (SDL2) the mixer runs on SDL's audio thread, on the device's clock. Without one
 * (headless, or no device found) each v-blank mixes the 800.8 frames that belong to it, so a run gives
 * the same sound every time and streams still take the time they should. Either way what is played can
 * be written to a .wav (--dump-audio FILE).
 *
 * The sources (streams: cri_adx.c, sound effects: tsnddrv.c) share data with the game's thread:
 * the game's side takes audio_lock() round every change. Only the game's thread reads the disc. */
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define AUDIO_RATE 48000

void audio_init(int headless, const char *wav);
void audio_open(void);                  /* with the window */
void audio_vblank(void);                /* once a v-blank, on the game's thread */
void audio_lock(void);
void audio_unlock(void);

void audio_pause(int on);               /* the options window is open: silence, and the sound's clock stands still */
void audio_in_front(int on);            /* the game's window has the keyboard (settings.quiet_behind) */

/* Time in v-blanks (59.94 a second) for pictures that go with sound: the sound's clock when a device
   plays, else the v-blanks counted. Only differences mean something. */
double audio_clock_vblanks(void);
/* Frames mixed so far (tests: when a sound started). */
uint64_t audio_frames(void);
/* OUTBREAK_TRACE_SOUND=1: log each stream and sound effect as it starts */
int audio_trace(void);

/* The sources. Each adds its frames to `mix` (left, right; 1.0 is full scale). */
void adx_mix(float *mix, int frames);
void adx_server(void);                  /* game's thread, once a v-blank: read ahead, move the states on */
void tsnd_mix(float *mix, int frames);

#ifdef __cplusplus
}
#endif
#endif
