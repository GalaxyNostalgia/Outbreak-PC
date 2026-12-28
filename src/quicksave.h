/* Quicksaves (offline): the game's own packed scenario (submain/midsave.c, what a typewriter saves) in files of ours beside the memory
 * cards. Loading goes the typewriter's way too: the scenario is left, and the title hands over to it at once. */
#ifndef QUICKSAVE_H
#define QUICKSAVE_H
#ifdef __cplusplus
extern "C" {
#endif
#define QUICK_SLOTS 5
typedef struct {
    int there;                  /* 0: empty */
    int scenario, character, difficulty, room;
    int minutes, seconds;       /* played */
    char when[24];              /* 2026-12-28 09:35 */
} QuickInfo;

void quick_init(const char *saves);             /* the folder with the memory cards */
const char *quick_can_save(void);               /* NULL, or why not now */
int quick_can_load(void);                       /* playing offline, or at the title */
int quick_save(int slot);                       /* 0-4; 1: done */
int quick_load(int slot);                       /* 1: on its way */
int quick_newest(void);                         /* a slot, or -1 */
int quick_oldest(void);                         /* the one to write next */
const QuickInfo *quick_info(int slot);
#ifdef __cplusplus
}
#endif
#endif
