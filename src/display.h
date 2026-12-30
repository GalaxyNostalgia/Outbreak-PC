#ifndef DISPLAY_H
#define DISPLAY_H

#ifdef __cplusplus
extern "C" {
#endif

/* The game window (SDL2), or headless frame dumps for testing. */
void display_init(int headless, const char *dump_dir);
void display_open(void);
/* --renderer gpu|software, --resolution window|original|N; 0 if it's neither */
int display_option(const char *name, const char *value);
void display_fast(void);                /* tests: as fast as it goes */
/* Show what the GS displays now and wait for the next 1/59.94 s field. */
void display_vsync(void);
/* The game stopped (unimplemented function): keep the last picture up until the window
   is closed; headless, write it to the dump folder. */
void display_hold(const char *why);
void display_message(const char *title, const char *text);      /* a message box, if there is a window */

/* For the options window. */
int display_has_gpu(void);              /* it can be chosen in this run */
int display_is_software(void);
void display_set_software(int on);
int display_resolution(void);           /* 0: the window's, else the original's times this */
void display_set_resolution(int r);
int display_max_resolution(void);
int display_scale(void);                /* the multiple drawn with now */
int display_fullscreen(void);
void display_set_fullscreen(int on);

#ifdef __cplusplus
}
#endif

#endif
