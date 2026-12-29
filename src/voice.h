/* Voice chat with the players of a match (voice.cpp), beside the game: a connection of its own to our server, nothing in the game's packets. Off at
   the start. The microphone is opened only while it is on in a match (or tried in the options window), and what it hears leaves this computer only
   while the talk key is held. How loud somebody is comes from where he stands in the game. */
#ifndef VOICE_H
#define VOICE_H
#ifdef __cplusplus
extern "C" {
#endif
void voice_begin(const char *server, const char *key, int seat);        /* a match has begun; key: the server's word for our seat */
void voice_end(void);
void voice_vblank(void);
void voice_mix(float *mix, int frames);         /* on the audio thread; adds to it (audio.h) */
int voice_speaks(int seat);                     /* 1: he is heard now (ours: our microphone goes out) */
const char *voice_state(void);                  /* a few words for the options window */
float voice_try(void);                          /* opens the microphone and says how loud it is, 0-1; -1: there is none. Closed when no longer asked */
extern int voice_mute[4];
#ifdef __cplusplus
}
#endif
#endif
