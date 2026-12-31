/* Keyboard and mouse for the PC port, laid out as in Capcom's own PC games: WASD, Shift runs, the right mouse button
 * aims, the left one attacks, F uses things.
 *
 * The game only knows a DualShock 2, so each key is turned into the pad's buttons, by what is going on: the same key can
 * be "attack" in play and "confirm" in a menu, and Esc opens the options in play but goes back in a menu. What a key
 * means is settled when it goes down and stays so until it is let go, or closing a menu with it would open the next one.
 * WASD is the left stick: the game itself then walks by the camera, and goes on straight over a camera cut while the
 * direction stays the same, which a key does exactly. The arrows are the d-pad (turning the character), as on the PS2.
 *
 * The keys are read from a text file next to the program (controls.txt), which is written the first time.
 */
#include "keys.h"
#include "log.h"
#include "pad_bits.h"
#include "thirdperson.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

enum { UP, DOWN, LEFT, RIGHT, ACTION, RUN, AIM, AIM_FREE, SPECIAL, TURN, RELOAD, ITEMS, MAP, SPEAK, COME, GO, HELP, THANKS, WAIT, CALL,
       PAUSE, OK, PAGE_BACK, PAGE_NEXT, ZOOM_IN, ZOOM_OUT, PAD_UP, PAD_DOWN, PAD_LEFT, PAD_RIGHT, CAMERA, TALK, ACTIONS };
static const struct { const char *name, *keys, *what, *group; } g_actions[ACTIONS] = {
    {"forward", "W", "by what the camera shows", "Walking"},
    {"backward", "S", "", NULL},
    {"left", "A", "", NULL},
    {"right", "D", "", NULL},
    {"action", "Left Mouse, F, E", "attack while aiming, else use, take, open; in menus: confirm", "Doing things"},
    {"run", "Left Shift, Right Shift", "hold", "Walking"},
    {"aim", "Right Mouse", "hold: aims at the nearest enemy; in menus: back", "Fighting"},
    {"aim ahead", "Left Ctrl, Middle Mouse", "hold: aims straight ahead", NULL},
    {"special", "Space", "the character's own move (Kevin's kick, a tackle...); in menus: confirm", NULL},
    {"quick turn", "Q", "", "Walking"},
    {"reload", "R", "hold", "Fighting"},
    {"items", "Tab, I", "", "Doing things"},
    {"map", "M", "", NULL},
    {"speak", "T", "says something that fits the moment", "Talking"},
    {"come on", "1", "", NULL},
    {"go", "2", "", NULL},
    {"help", "3", "", NULL},
    {"thanks", "4", "", NULL},
    {"wait", "5", "", NULL},
    {"call", "C", "hold, with the four above: the names of the others, yes, no", NULL},
    {"pause", "Escape, Backspace", "the game's own options; in menus: back; in a movie: skips it", "Doing things"},
    {"start", "Return, Keypad Enter", "at the title; confirm; in a movie: skips it", NULL},
    {"page back", "Q, PageUp", "", "Only in menus and on the map"},
    {"page next", "E, PageDown", "", NULL},
    {"zoom in", "Wheel Up", "", NULL},
    {"zoom out", "Wheel Down", "", NULL},
    {"original up", "Up", "ahead, whatever the camera shows", "The PS2's own steering"},
    {"original down", "Down", "", NULL},
    {"original left", "Left", "turns the character", NULL},
    {"original right", "Right", "", NULL},
    {"camera", "V", "third person or the original cameras", "The camera"},
    {"talk", "B", "hold: the others of an online match hear your microphone (F1, page Online: voice chat)", "Talking"},
};

/* Key names by their USB numbers: letters and digits are written out in keys_number. */
static const struct { const char *name; int key; } g_names[] = {
    {"Return", 40}, {"Enter", 40}, {"Escape", 41}, {"Esc", 41}, {"Backspace", 42}, {"Tab", 43}, {"Space", 44}, {"-", 45}, {"=", 46},
    {"[", 47}, {"]", 48}, {"\\", 49}, {";", 51}, {"'", 52}, {"`", 53}, {"Comma", 54}, {".", 55}, {"/", 56}, {"CapsLock", 57},
    {"Insert", 73}, {"Home", 74}, {"PageUp", 75}, {"Delete", 76}, {"End", 77}, {"PageDown", 78}, {"Right", 79}, {"Left", 80}, {"Down", 81},
    {"Up", 82}, {"Keypad /", 84}, {"Keypad *", 85}, {"Keypad -", 86}, {"Keypad +", 87}, {"Keypad Enter", 88}, {"Keypad .", 99}, {"<", 100},
    {"Left Ctrl", 224}, {"Left Shift", 225}, {"Left Alt", 226}, {"Right Ctrl", 228}, {"Right Shift", 229}, {"Right Alt", 230},
    {"Left Mouse", KEY_MOUSE_LEFT}, {"Right Mouse", KEY_MOUSE_RIGHT}, {"Middle Mouse", KEY_MOUSE_MIDDLE}, {"Mouse 4", KEY_MOUSE_BACK},
    {"Mouse 5", KEY_MOUSE_FORWARD}, {"Wheel Up", KEY_WHEEL_UP}, {"Wheel Down", KEY_WHEEL_DOWN},
};

static char g_path[260];
static uint32_t g_does[KEY_COUNT];      /* a bit per action */

typedef struct {
    uint8_t down;       /* 1 held, 2 let go but not read long enough yet */
    uint8_t fresh;      /* not read yet: what it means is still open */
    uint32_t does;      /* the actions it stands for since it went down */
    uint32_t from;      /* the v-blank of its first reading */
} Key;
static Key g_key[KEY_COUNT];
#define SHORTEST 4      /* v-blanks: the game reads the pad every second one, and a click can be shorter than that */

static int same(const char *a, const char *b) {
    while (*a && *b && tolower((unsigned char)*a) == tolower((unsigned char)*b)) a++, b++;
    return !*a && !*b;
}

int keys_number(const char *name) {
    unsigned n;
    if (name[0] && !name[1]) {
        int c = toupper((unsigned char)name[0]);
        if (c >= 'A' && c <= 'Z') return 4 + c - 'A';
        if (c >= '1' && c <= '9') return 30 + c - '1';
        if (c == '0') return 39;
    }
    for (size_t i = 0; i < sizeof g_names / sizeof g_names[0]; i++)
        if (same(name, g_names[i].name)) return g_names[i].key;
    if (sscanf(name, "Keypad %u", &n) == 1 && n < 10) return n ? 88 + (int)n : 98;
    if (sscanf(name, "Key %u", &n) == 1 && n < 256) return (int)n;
    return -1;
}

const char *keys_key_name(int key) {
    static char s[16];
    for (size_t i = 0; i < sizeof g_names / sizeof g_names[0]; i++)
        if (g_names[i].key == key) return g_names[i].name;
    if (key >= 4 && key < 30) snprintf(s, sizeof s, "%c", 'A' + key - 4);
    else if (key >= 30 && key < 40) snprintf(s, sizeof s, "%d", (key - 29) % 10);
    else if (key >= 89 && key < 99) snprintf(s, sizeof s, "Keypad %d", (key - 88) % 10);
    else snprintf(s, sizeof s, "Key %d", key);
    return s;
}

/* "W, Up": every key of the list does the action. */
static void bind(int action, const char *list, const char *where) {
    while (*list) {
        char name[32];
        size_t n = strcspn(list, ","), a = 0, b = n;
        while (a < b && isspace((unsigned char)list[a])) a++;
        while (b > a && isspace((unsigned char)list[b - 1])) b--;
        if (b > a) {
            snprintf(name, sizeof name, "%.*s", (int)(b - a), list + a);
            int k = keys_number(name);
            if (k < 0) log_warn("keys: %s: there is no key \"%s\" (for \"%s\")", where, name, g_actions[action].name);
            else g_does[k] |= 1u << action;
        }
        list += n;
        if (*list) list++;
    }
}

int keys_actions(void) { return ACTIONS; }
const char *keys_action(int a, const char **what, const char **group) {
    const char *g = NULL;
    for (int i = a; i >= 0 && !g; i--) g = g_actions[i].group;
    *what = g_actions[a].what;
    *group = g;
    return g_actions[a].name;
}

/* The keys of an action, the first ones first. */
int keys_of(int a, int *list, int max) {
    int n = 0;
    for (int k = 0; k < KEY_PAD_TURN && n < max; k++)
        if (g_does[k] >> a & 1) list[n++] = k;
    return n;
}

void keys_unbind(int a, int key) { g_does[key] &= ~(1u << a); }

/* A key does one thing in play, and may do another in menus: it leaves what it did before. */
void keys_bind(int a, int key) {
    const uint32_t menus = 1u << PAGE_BACK | 1u << PAGE_NEXT | 1u << ZOOM_IN | 1u << ZOOM_OUT;
    g_does[key] &= menus >> a & 1 ? ~menus : menus;
    g_does[key] |= 1u << a;
}

void keys_defaults(void) {
    memset(g_does, 0, sizeof g_does);
    for (int a = 0; a < ACTIONS; a++) bind(a, g_actions[a].keys, "our own");
}

void keys_save(void) {
    int list[8];
    if (!g_path[0]) return;
    FILE *f = fopen(g_path, "w");
    if (!f) {
        log_warn("keys: can't write %s", g_path);
        return;
    }
    fputs("# The keys of Biohazard Outbreak PC. The options window (F1) changes them; so can you, here.\n"
          "# More than one key: put commas between them. Delete this file to get the first keys back.\n"
          "# Keys go by their place on an English keyboard. Names: A-Z, 0-9, Space, Return, Escape, Tab, Backspace, Left Shift,\n"
          "# Left Ctrl, Left Alt, Up, Down, Left, Right, PageUp, PageDown, Home, End, Insert, Delete, Keypad 0-9, Keypad Enter,\n"
          "# Comma, Left Mouse, Right Mouse, Middle Mouse, Mouse 4, Mouse 5, Wheel Up, Wheel Down\n\n", f);
    for (int a = 0; a < ACTIONS; a++) {
        int n = keys_of(a, list, 8);
        if (g_actions[a].what[0]) fprintf(f, "# %s\n", g_actions[a].what);
        fprintf(f, "%s =", g_actions[a].name);
        for (int i = 0; i < n; i++) fprintf(f, "%s %s", i ? "," : "", keys_key_name(list[i]));
        fputc('\n', f);
    }
    fclose(f);
}

void keys_load(const char *path) {
    char line[256];
    uint32_t set = 0;
    FILE *f = path ? fopen(path, "r") : NULL;
    snprintf(g_path, sizeof g_path, "%s", path ? path : "");
    memset(g_does, 0, sizeof g_does);
    while (f && fgets(line, sizeof line, f)) {
        char *p = line, *eq;
        if (!strncmp(p, "\xEF\xBB\xBF", 3)) p += 3;    /* Notepad's mark */
        while (isspace((unsigned char)*p)) p++;
        if (!*p || *p == '#') continue;
        eq = strchr(p, '=');
        if (eq) {
            char *e = eq;
            while (e > p && isspace((unsigned char)e[-1])) e--;
            *e = 0;
        }
        int a = 0;
        while (a < ACTIONS && !same(p, g_actions[a].name)) a++;
        if (!eq || a == ACTIONS) {
            log_warn("keys: %s: can't read \"%s\"", path, p);
            continue;
        }
        set |= 1u << a;
        bind(a, eq + 1, path);
    }
    const int had = f != NULL;
    if (f) fclose(f);
    for (int a = 0; a < ACTIONS; a++)
        if (!(set >> a & 1)) bind(a, g_actions[a].keys, "our own");     /* the file doesn't mention it */
    if (!had) keys_save();
}

/* What the game is doing, from its own state (game.h, mapmenu.h, object.h). */
enum { OUTSIDE, MOVIE, MENU, TEXT, PLAY };
extern int8_t D_0048BF60[];             /* the game's state */
extern uint8_t game__D_00720BE0[];      /* the item page and the map */
extern uint8_t D_00476DD0[];      /* the characters */
#ifdef VERSION_F2
#define CHARACTER 0x1100
#else
#define CHARACTER 0x10E0
#endif
static int doing(void) {
    if (D_0048BF60[0] != 2) return D_0048BF60[0x3C] > 1 ? MOVIE : OUTSIDE;  /* the title and its menus, a room being loaded, the results */
    if (D_0048BF60[0x3C] > 1) return MOVIE;
    if (D_0048BF60[0xC4] || game__D_00720BE0[4]) return MENU;               /* the options; the item page or the map */
    /* what our own character does: past standing and walking, it reads, is asked something, opens a door... */
    const uint8_t *act = D_00476DD0 + (D_0048BF60[0x1D] & 3) * CHARACTER + 8;
    if (act[0] == 1 && act[1] > 11 && !(act[1] >= 72 && act[1] <= 78) && !(act[1] >= 116 && act[1] <= 119) && act[1] != 222) return TEXT;
    return PLAY;
}

/* The options' controller types A-F change round what Cross, Circle and Square do; the keys stay what they are. A row of the
 * table has what Square, Cross and Circle count as. */
enum { DO_RUN = 0x10, DO_ACTION = 0x20, DO_SPEAK = 0x100 };
extern uint8_t D_00306590[];
extern uint32_t D_002168C0[][3];
static uint16_t button_for(uint32_t what) {
    static const uint16_t raw[3] = {BTN_SQUARE, BTN_CROSS, BTN_CIRCLE};
    const uint32_t *row = D_002168C0[D_00306590[0x2C] < 6 ? D_00306590[0x2C] : 0];
    for (int i = 0; i < 3; i++)
        if (row[i] == what) return raw[i];
    return what == DO_RUN ? BTN_CROSS : what == DO_ACTION ? BTN_CIRCLE : BTN_SQUARE;
}

void keys_event(int key, int down, uint32_t vblank) {
    Key *k;
    g_does[KEY_PAD_TURN] = 1u << TURN;
    g_does[KEY_PAD_SPECIAL] = 1u << SPECIAL;
    if (key < 0 || key >= KEY_COUNT || !g_does[key]) return;
    k = &g_key[key];
    if (down) {
        k->down = 1;
        k->fresh = 1;
    } else if (k->down) {
        if (k->fresh || vblank - k->from < SHORTEST) k->down = 2;
        else k->down = 0;
    }
}

void keys_release_all(void) {
    memset(g_key, 0, sizeof g_key);
}

int keys_talk(void) {
    for (int i = 0; i < KEY_COUNT; i++)
        if (g_key[i].down && g_does[i] >> TALK & 1) return 1;
    return 0;
}

#define DOES(a) (does >> (a) & 1)
int keys_read(uint32_t vblank, uint16_t *buttons, uint8_t stick[4]) {
    static uint32_t aim_from, turn_from, special_from;
    static uint8_t aiming, turning, special;
    const uint32_t pages = 1u << PAGE_BACK | 1u << PAGE_NEXT;
    int now = doing(), any = 0, x, y;
    uint32_t does = 0;
    uint16_t b = 0;

    for (int i = 0; i < KEY_COUNT; i++) {
        Key *k = &g_key[i];
        if (!k->down) continue;
        if (k->fresh) {         /* what does it mean here? */
            uint32_t d = g_does[i], m = d & 0xFu << PAD_UP;
            k->fresh = 0;
            k->from = vblank;
            m |= d & (0xFu << UP | 1u << ITEMS | 1u << MAP);
#define IS(a) (d >> (a) & 1)
            switch (now) {
            case MENU:
                if (d & pages) { m |= d & pages; break; }
                m |= d & (1u << ZOOM_IN | 1u << ZOOM_OUT);
                if (game__D_00720BE0[4] != 1 && (IS(ITEMS) || IS(MAP))) {     /* the key that opened it closes it: START does so
                                                                                 only for the item page */
                    m &= ~(1u << ITEMS | 1u << MAP);
                    m |= 1u << (D_0048BF60[0xC4] ? PAUSE : RUN);
                }
                if (IS(ACTION) || IS(SPECIAL) || IS(OK)) m |= 1u << ACTION;
                if (IS(PAUSE) || IS(AIM)) m |= 1u << (D_0048BF60[0xC4] ? PAUSE : RUN);  /* the options close with SELECT; else
                                                                                           cancel is the button that runs */
                break;
            case OUTSIDE:
                if (IS(ACTION) || IS(SPECIAL)) m |= 1u << ACTION;
                if (IS(OK)) m |= 1u << OK;
                if (IS(PAUSE) || IS(AIM)) m |= 1u << RUN;
                m |= d & (pages & ~(IS(ACTION) ? pages : 0));
                break;
            case MOVIE:
                if (IS(PAUSE) || IS(OK) || IS(SPECIAL)) m |= 1u << ITEMS;       /* START skips it */
                break;
            case TEXT:
                m |= d & ~pages & ~(1u << SPECIAL | 1u << OK | 1u << PAUSE);
                if (IS(SPECIAL) || IS(OK)) m |= 1u << ACTION;
                if (IS(PAUSE)) m |= 1u << RUN;
                break;
            default:
                m = d & ~pages;
                if (IS(CAMERA)) camera3_toggle();
                if (IS(OK)) m = (m & ~(1u << OK)) | 1u << ACTION;
                break;
            }
#undef IS
            k->does = m;
        }
        does |= k->does;
        any = 1;
        if (k->down == 2 && vblank - k->from >= SHORTEST) k->down = 0;
    }
    if (!any && !turning) {
        aiming = special = 0;
        return 0;
    }

    const uint16_t action = button_for(DO_ACTION), run = button_for(DO_RUN);
    if (DOES(ACTION)) b |= action;
    if (DOES(RUN)) b |= run;
    if (DOES(AIM)) b |= BTN_R1;
    if (DOES(AIM_FREE)) b |= BTN_R2;
    if (DOES(RELOAD)) b |= BTN_L1;
    if (DOES(ITEMS)) b |= BTN_START;
    if (DOES(MAP)) b |= BTN_TRIANGLE;
    if (DOES(SPEAK)) b |= button_for(DO_SPEAK);
    if (DOES(CALL)) b |= BTN_L2;
    if (DOES(WAIT)) b |= BTN_R3;
    if (DOES(PAUSE)) b |= BTN_SELECT;
    if (DOES(OK)) b |= BTN_START | action;
    if (DOES(PAGE_BACK)) b |= BTN_L1;
    if (DOES(PAGE_NEXT)) b |= BTN_R1;
    if (DOES(PAD_UP)) b |= BTN_UP;
    if (DOES(PAD_DOWN)) b |= BTN_DOWN;
    if (DOES(PAD_LEFT)) b |= BTN_LEFT;
    if (DOES(PAD_RIGHT)) b |= BTN_RIGHT;

    x = DOES(RIGHT) - DOES(LEFT);
    y = DOES(DOWN) - DOES(UP);
    if (now == OUTSIDE || now == MENU) {        /* some menus only know the d-pad; both together count once */
        if (x) b |= x < 0 ? BTN_LEFT : BTN_RIGHT;
        if (y) b |= y < 0 ? BTN_UP : BTN_DOWN;
    }
    if (x) stick[2] = x < 0 ? 0 : 0xFF;
    if (y) stick[3] = y < 0 ? 0 : 0xFF;

    /* the right stick: the four things to say, and the map's zoom */
    if (DOES(GO) || DOES(ZOOM_IN)) stick[1] = 0;
    else if (DOES(COME) || DOES(ZOOM_OUT)) stick[1] = 0xFF;
    else if (DOES(HELP)) stick[0] = 0;
    else if (DOES(THANKS)) stick[0] = 0xFF;

    /* the special move: aim, and once the weapon is up, the button that runs */
    if (DOES(AIM) || DOES(AIM_FREE)) {
        if (!aiming) aim_from = vblank;
        aiming = 1;
    } else {
        aiming = 0;
    }
    if (DOES(SPECIAL)) {
        if (!special) special_from = aiming && vblank - aim_from > 12 ? vblank - 12 : vblank;
        special = 1;
        if (!aiming) b |= BTN_R1;
        if (vblank - special_from >= 12) b |= run;
        else b &= (uint16_t)~run;
    } else {
        special = 0;
    }

    /* the quick turn: back, and then the button that runs, by itself; once for each press */
    if (DOES(TURN) && !turning && now == PLAY) {
        turning = 1;
        turn_from = vblank;
    }
    if (turning) {
        uint32_t t = vblank - turn_from;
        if (t < 12) {
            b = (uint16_t)(BTN_DOWN | (t >= 4 ? run : 0));
            stick[0] = stick[1] = stick[2] = stick[3] = 0x80;
        } else if (!DOES(TURN)) {
            turning = 0;
        }
    }
    *buttons |= b;
    return 1;
}
