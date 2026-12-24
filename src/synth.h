#ifndef PC_SYNTH_H
#define PC_SYNTH_H

/* The synthesizer behind the sound effects (synth.c): banks of PS2 ADPCM samples in Sony's "SCEI"
 * header + body format, 48 voices and the reverb of the PS2's sound chip. A port has one bank and 16
 * channels; the sequencer (tsnddrv.c) plays notes on them. Everything here runs under audio_lock(). */
#include <stdint.h>

#define SYNTH_PORTS 14
#define SYNTH_CHANNELS 16

/* Copies a bank for the port (its voices stop). 0 if it can be used. */
int synth_bank(int port, const uint8_t *head, uint32_t head_size, const uint8_t *body, uint32_t body_size);
void synth_program(int port, int ch, int program);
void synth_volume(int port, int ch, int vol);           /* 0-127 */
void synth_pan(int port, int ch, int pan);              /* 0-127, 64 the middle */
void synth_bend(int port, int ch, int bend);            /* 0-0x3FFF, 0x2000 none */
void synth_note_on(int port, int ch, int note, int velocity);
void synth_note_off(int port, int ch, int note);        /* the voices fade as their envelope says */
void synth_all_notes_off(int port, int ch);
void synth_silence(int port, int ch);                   /* at once (ch -1: the whole port) */
int synth_sounding(int port, int ch);                   /* voices in use */

void synth_port_volume(int port, int vol);              /* 0x100: as recorded */
void synth_mute(int on);
void synth_mono(int on);
/* One of the chip's reverb set-ups: its 32 registers (NULL: off), and how loud it is (0x7FFF: full). */
void synth_reverb(const uint16_t *regs, int depth);

void synth_mix(float *mix, int frames);

#endif
