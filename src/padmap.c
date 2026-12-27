/* Which button of the controller does what: kept in settings.txt, changed in the options window. */
#include "controller.h"
#include "settings.h"

#include <ctype.h>
#include <string.h>

/* In settings.txt: "pad circle = B". */
static const struct { const char *name; int button; } g_do[PADDO_COUNT] = {
    [PADDO_CIRCLE] = {"circle", 1}, [PADDO_CROSS] = {"cross", 0}, [PADDO_SQUARE] = {"square", 2}, [PADDO_TRIANGLE] = {"triangle", 3},
    [PADDO_R1] = {"R1", 10}, [PADDO_R2] = {"R2", PADIN_RT}, [PADDO_L1] = {"L1", 9}, [PADDO_L2] = {"L2", PADIN_LT},
    [PADDO_START] = {"start", 6}, [PADDO_SELECT] = {"select", 4}, [PADDO_R3] = {"R3", 8}, [PADDO_L3] = {"L3", 7},
    [PADDO_UP] = {"up", 11}, [PADDO_DOWN] = {"down", 12}, [PADDO_LEFT] = {"left", 13}, [PADDO_RIGHT] = {"right", 14},
    [PADDO_TURN] = {"quick turn", -1}, [PADDO_SPECIAL] = {"special move", -1},
};
/* By SDL's numbers: on an Xbox controller, and on a PlayStation's where it differs. */
static const struct { const char *xbox, *sony; } g_button[PADIN_COUNT] = {
    {"A", "Cross"}, {"B", "Circle"}, {"X", "Square"}, {"Y", "Triangle"}, {"Back", "Create"}, {"Guide", "PS"}, {"Start", "Options"},
    {"Left stick pressed", 0}, {"Right stick pressed", 0}, {"LB", "L1"}, {"RB", "R1"}, {"D-pad up", 0}, {"D-pad down", 0}, {"D-pad left", 0}, {"D-pad right", 0},
    {"Extra button", "Microphone"}, {"Paddle 1", 0}, {"Paddle 2", 0}, {"Paddle 3", 0}, {"Paddle 4", 0}, {"Touchpad", 0},
    {"LT", "L2"}, {"RT", "R2"},
};
int pad_map[PADDO_COUNT] = {1, 0, 2, 3, 10, PADIN_RT, 9, PADIN_LT, 6, 4, 8, 7, 11, 12, 13, 14, -1, -1};

void pad_map_defaults(void) {
    for (int i = 0; i < PADDO_COUNT; i++) pad_map[i] = g_do[i].button;
}

void pad_map_bind(int what, int button) {
    for (int i = 0; i < PADDO_COUNT; i++)
        if (pad_map[i] == button) pad_map[i] = i != what && pad_map[what] >= 0 && what < PADDO_TURN && i < PADDO_TURN ? pad_map[what] : -1;   /* they change places */
    pad_map[what] = button;
}

int pad_map_line(const char *name, size_t n, const char *value) {
    if (n < 5 || strncmp(name, "pad ", 4)) return 0;
    for (int i = 0; i < PADDO_COUNT; i++) {
        if (strlen(g_do[i].name) != n - 4 || strncmp(name + 4, g_do[i].name, n - 4)) continue;
        while (*value == ' ') value++;
        size_t len = strlen(value);
        while (len && isspace((unsigned char)value[len - 1])) len--;
        pad_map[i] = -1;
        for (int b = 0; b < PADIN_COUNT; b++)
            if (strlen(g_button[b].xbox) == len && !strncmp(value, g_button[b].xbox, len)) pad_map[i] = b;
        return 1;
    }
    return 0;
}

void pad_map_save(FILE *f) {
    fputs("# The controller's buttons, by an Xbox controller's names, for the PS2's:\n", f);
    for (int i = 0; i < PADDO_COUNT; i++) fprintf(f, "pad %s = %s\n", g_do[i].name, pad_map[i] < 0 ? "none" : g_button[pad_map[i]].xbox);
}

const char *pad_button_name(int b) {
    if (b < 0 || b >= PADIN_COUNT) return "none";
#ifdef HAVE_SDL2
    if (pc_pad_is_sony() && g_button[b].sony) return g_button[b].sony;
#endif
    return g_button[b].xbox;
}
