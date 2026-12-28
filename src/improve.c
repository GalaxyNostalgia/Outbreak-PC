/* The port's improvements over the original: which there are, whether each is on, and the small ones' own code (the others' is
 * where they belong: sofdec.c, gpu.cpp, the game's own files). The game asks through decomp/include/pcport.h.
 *
 * They are on at the start; "Original game" turns all of them off. Each says what it may do online (docs/OPTIONS.md, "Which
 * options work online"), and that is applied here, so no caller has to think of it.
 */
#include "improve.h"
#include "gs.h"
#include "settings.h"

#include <stdint.h>
#include <stdlib.h>

const Improvement improvements[PC_IMPROVEMENTS] = {
    [PC_WIDE] = {"wide picture", IMPROVE_OURS, "16:9",
                 "Rooms are shown wider, menus and text keep their shape, films lose their black bars. In a 4:3 window nothing changes (graphics card only)."},
    [PC_SMOOTH] = {"60 pictures a second", IMPROVE_OURS, "60 fps",
                   "A picture between every two of the game's 30 steps a second. Nothing in the game gets faster (graphics card only)."},
    [PC_DIRECTION] = {"keep walking when the camera changes", IMPROVE_OURS, "Keep walking when the camera changes",
                      "Hold a direction and you go on that way after the camera changes, also when the stick moves a little."},
    [PC_SHADOWS] = {"shadows end at the ground", IMPROVE_OURS, "Shadows stay on the ground",
                    "On stairs and ledges the original's shadows run on down the wall below."},
    [PC_SCENES] = {"clean cutscenes", IMPROVE_OURS, "Clean start and end of cutscenes",
                   "Hides the few pictures in which characters let go of what they hold, or stand in an empty room."},
    [PC_MOVIES] = {"better movies", IMPROVE_OURS, "Smoother movies",
                   "Takes the blocks out of the disc's 512 x 320 movies and enlarges them with a better filter (graphics card only)."},
    [PC_BELL] = {"hellfire's bell counts", IMPROVE_OURS, "The bell in \"hellfire\" counts",
                 "In the original it never counts as an event, so INFINITY can't be opened. Ring it once with this on."},
    [PC_DOORS] = {"faster doors", IMPROVE_OFFLINE, "Faster doors while running",
                  "Hold run, or press confirm again, and a door takes a good second instead of four. Otherwise it's as in the original."},
    [PC_PARTNERS] = {"partners listen", IMPROVE_OFFLINE, "Partners stay with you and listen",
                     "They come along when you change rooms. \"Come on!\" and \"Help!\" bring both, \"Wait!\" makes them stay. After \"Go!\" they go their own way."},
    [PC_KEYS] = {"partners on the map", IMPROVE_OFFLINE, "The map shows your partners",
                 "In the rooms that you know. With an O beside one who carries an item that the scenario needs."},
};

int func_001AF4D0(void);        /* the game's: 1 offline */

int pc_improved(int what) {
    if (settings.original || !settings.improve[what]) return 0;
    return improvements[what].online == IMPROVE_OURS || func_001AF4D0();
}

int pc_pages_pause(void) { return settings.pages_pause && !settings.original && func_001AF4D0(); }

/* --- Doors (charmove.c func_0063CAD0, actsladder.c) ------------------------------------------------------
 *
 * Of the four seconds a door takes, a fifth of one is loading; the rest is how it's staged. Someone in a hurry gets the same steps,
 * three at a time, and shorter fades. Once in a hurry, it stays so until our player stands in the next room. */
extern uint32_t pc_vblank_count;
#define DOOR_STEPS 3

static struct {
    int hurry;
    uint32_t last;              /* v-blank of the last step */
} g_door;

int pc_door_steps(int own, int run, int confirm, int arriving) {
    if (!own) return 1;
    const uint32_t gap = pc_vblank_count - g_door.last;
    const int begins = gap > (arriving ? 240 : 8);
    g_door.last = pc_vblank_count;
    if (begins) g_door.hurry = 0;
    if ((run || (confirm && !begins)) && pc_improved(PC_DOORS)) g_door.hurry = 1;    /* the press that opened it doesn't count */
    return g_door.hurry ? DOOR_STEPS : 1;
}

int pc_door_hurry(void) {
    const uint32_t gap = pc_vblank_count - g_door.last;
    return !g_door.hurry || gap >= 240 ? 0 : gap < 8 ? 2 : 1;
}

/* A matter of taste: as in the original at the start (options.cpp, "Picture"). */
int pc_text_size(void) { return settings.original || settings.text_size < 100 ? 100 : settings.text_size; }

/* --- 16:9 (the drawing is in gpu.cpp) ------------------------------------------------------------------- */

extern int8_t D_0048BF60[];     /* the game's state (game.h) */
extern uint8_t D_002F8860[];    /* its black bars: first how they are, 1: there or coming */
int sofdec_rows(void);

/* The shape (gs.h) of the picture that is begun now. */
int improve_shape(void) {
    const int state = D_0048BF60[0], rows = sofdec_rows();
    if (rows) return rows == 320 ? GS_BAND : GS_WHOLE;          /* a movie: with bars, or in the TV's shape */
    if (state == 4 && D_002F8860[0] == 1) return GS_BAND;       /* a cutscene that the game draws, with its bars (main/fade.c) */
    return (state >= 1 && state <= 4) || state == 14 ? GS_WIDE : GS_WHOLE;      /* play, and what comes between; or the title, the results */
}

/* --- The direction kept over a change of camera (charmove.c func_006307E0) ---------------------------
 *
 * The stick means a direction as the camera shows it. While it's held, the camera it was first pushed under goes on
 * counting, however often the picture changes; it ends when the stick is let go, or pushed clearly another way. */
#define ANOTHER_WAY 0x2AAA      /* 60 degrees: more than one step of the keyboard's eight directions */

static struct {
    int held;                   /* since the last v-blank with the stick at rest */
    int kept;                   /* an old camera counts */
    int16_t view, stick, last;  /* that camera; the stick at the cut; the camera of the last time */
    int room;
} g_way;

short pc_stick_heading(short view, short stick, short heading, int cut, int room) {
    if (!g_way.held) {
        g_way.kept = 0;
    } else if (room != g_way.room) {    /* through a door: on into the room, the way we came out of it */
        g_way.kept = 1;
        g_way.view = (int16_t)(heading - stick);
        g_way.stick = stick;
    } else if (cut) {
        if (!g_way.kept) g_way.view = g_way.last;
        g_way.kept = 1;
        g_way.stick = stick;
    }
    if (g_way.kept && abs((int16_t)(stick - g_way.stick)) > ANOTHER_WAY) g_way.kept = 0;
    g_way.held = 1;
    g_way.room = room;
    g_way.last = view;
    return (short)((g_way.kept ? g_way.view : view) + stick);
}

void pc_stick_released(void) { g_way.held = 0; }

/* --- The bell of hellfire (submain/records.c) --------------------------------------------------------- */

int pc_bell_rung(int asked, int rung) {
    static int since = 1000, before = 1;
    since = asked ? 0 : since < 1000 ? since + 1 : since;
    const int now = rung && !before && since < 60;
    before = rung;
    return now;
}

/* --- The picture hidden for a moment (gametask.c) ----------------------------------------------------- */

static int g_hidden;
void pc_hide_picture(int vblanks) { g_hidden = vblanks; }
int improve_hidden(void) { return g_hidden > 0; }
void improve_vblank(void) { if (g_hidden > 0) g_hidden--; }
