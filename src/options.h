/* The options window (options.cpp): F1 opens it over the game, which waits meanwhile. */
#ifndef OPTIONS_H
#define OPTIONS_H
#ifdef __cplusplus
extern "C" {
#endif
/* SDL's window, and its OpenGL context or (without OpenGL) its SDL_Renderer */
void options_init(void *window, void *gl, void *renderer);
int options_event(const void *sdl_event);       /* 1: it was for the options window, not for the game */
int options_open(void);
void options_close(void);
int options_live(void);                         /* open, and the game's picture is to go on behind it (page "Camera") */
void options_draw(void);                        /* after the game's picture */
#ifdef __cplusplus
}
#endif
#endif
