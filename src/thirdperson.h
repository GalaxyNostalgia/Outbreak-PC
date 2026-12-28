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
int camera3_can(void);                          /* it may be switched on: offline, not the "Original game" */
void camera3_mouse(int dx, int dy);             /* the mouse moved */
void camera3_stick(const unsigned char stick[2]);   /* the right stick, once a reading */
int camera3_crosshair(void);                    /* aiming a gun: 1 */
void camera3_toggle(void);
#ifdef __cplusplus
}
#endif
#endif
