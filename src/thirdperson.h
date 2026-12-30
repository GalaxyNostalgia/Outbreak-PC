/* The third-person camera (thirdperson.c): what the rest of the port asks and tells it. The game's side is in decomp/include/pcport.h. */
#ifndef THIRDPERSON_H
#define THIRDPERSON_H
#ifdef __cplusplus
extern "C" {
#endif
int camera3_active(void);                       /* the picture is ours at this moment */
int camera3_turns(void);                        /* and the mouse and the right stick turn it: no menu is up */
int camera3_steady(void);                       /* and was in the last steps too, in this room */
int camera3_quick(void);                        /* it turned so far in this step (7 degrees) that nothing drawn half way fits together */
int camera3_can(void);                          /* it may be switched on: offline or in our own match, not the "Original game" */
void camera3_mouse(int dx, int dy);             /* the mouse moved */
void camera3_stick(const unsigned char stick[2]);   /* the right stick, once a reading */
void camera3_by_pad(int pad);                   /* he aims with the controller (1), or with mouse and keys (0) */
int camera3_crosshair(void);                    /* aiming a gun: 1 */
void camera3_toggle(void);
int camera3_can_preview(void);                  /* a scenario is being played, with nothing in the way: the options window may show the camera's changes at once */
void camera3_preview(int on, int aim);          /* on: the game stands still, only the camera goes on; aim: as when he aims */
#ifdef __cplusplus
}
#endif
#endif
