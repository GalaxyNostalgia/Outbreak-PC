#include "quicksave.h"
#include "lobby.h"
#include "log.h"
#include "settings.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#define make_dir(p) _mkdir(p)
#else
#define make_dir(p) mkdir(p, 0755)
#endif

extern uint8_t D_002FAD60[0x7000];      /* the packed scenario */
extern uint8_t D_002F88B0[0x30];        /* how the game was started: scenario, character, difficulty... */
extern int8_t D_0048BF60[];             /* GameState (game.h) */
extern uint8_t D_00306590[];            /* Options (options.h) */
extern uint8_t D_00476DD0[];            /* the players (object.h) */
int32_t func_001AF4D0(void);            /* offline */
void func_0034E1C0(void);               /* packs it (submain/midsave.c) */

#define MAGIC 0x3156534F                /* "OSV1" */
typedef struct {
    uint32_t magic, size, sum;
    int32_t scenario, character, difficulty, room, played;      /* played: steps, 30 a second */
    char when[24];
    uint8_t start[0x30];
    uint8_t game[0x7000];
} QuickFile;

static char g_dir[400] = "saves";
static QuickInfo g_info[QUICK_SLOTS];
static QuickFile g_load;                /* on its way */
static int g_stage;                     /* 1: leave the scenario, 2: the title hands over */

static uint32_t sum_of(const QuickFile *f) {
    uint32_t h = 2166136261u;
    const uint8_t *p = f->start;
    for (size_t i = 0; i < sizeof f->start + sizeof f->game; i++) h = (h ^ p[i]) * 16777619u;
    return h;
}

static void path_of(int slot, char *out, size_t n, const char *end) { snprintf(out, n, "%s/quicksave-%d%s", g_dir, slot + 1, end); }

static int read_slot(int slot, QuickFile *f) {
    char path[440];
    path_of(slot, path, sizeof path, ".sav");
    FILE *in = fopen(path, "rb");
    if (!in) return 0;
    const int ok = fread(f, 1, sizeof *f, in) == sizeof *f && f->magic == MAGIC && f->size == sizeof *f && f->sum == sum_of(f);
    fclose(in);
    if (!ok) log_warn("quicksave: %s is damaged or from another version", path);
    f->when[sizeof f->when - 1] = 0;
    return ok;
}

static void note_slot(int slot, const QuickFile *f) {
    QuickInfo *q = &g_info[slot];
    *q = (QuickInfo){1, f->scenario, f->character, f->difficulty, f->room, f->played / 30 / 60, f->played / 30 % 60, ""};
    snprintf(q->when, sizeof q->when, "%s", f->when);
}

void quick_init(const char *saves) {
    static QuickFile f;
    if (saves) snprintf(g_dir, sizeof g_dir, "%s", saves);
    for (int i = 0; i < QUICK_SLOTS; i++) {
        g_info[i].there = 0;
        if (read_slot(i, &f)) note_slot(i, &f);
    }
}

const QuickInfo *quick_info(int slot) { return &g_info[slot]; }

int quick_newest(void) {
    int at = -1;
    for (int i = 0; i < QUICK_SLOTS; i++)
        if (g_info[i].there && (at < 0 || strcmp(g_info[i].when, g_info[at].when) > 0)) at = i;
    return at;
}
int quick_oldest(void) {
    int at = 0;
    for (int i = 0; i < QUICK_SLOTS; i++) {
        if (!g_info[i].there) return i;
        if (strcmp(g_info[i].when, g_info[at].when) < 0) at = i;
    }
    return at;
}

const char *quick_can_save(void) {
#ifdef VERSION_F2
    if (1) return "Quicksaves aren't made for File 2 yet.";
#endif
    const uint8_t *me = D_00476DD0;
    if (settings.original) return "Off while \"Original game\" is on (page Improvements).";
    if (g_stage || D_00306590[0] == 0 || D_0048BF60[0] != 2) return "You can save while you play a scenario.";
    if (!func_001AF4D0()) return "Not online.";
    if (D_0048BF60[0x28] || D_0048BF60[0xC7] || D_0048BF60[0xA6] || D_0048BF60[0xA7] || D_00306590[0x18]) return "Not in the middle of a scene.";
    if (*(const int16_t *)(me + 0x544) <= 0) return "Too late for that.";
    if (D_0048BF60[0xC4]) return "Close the game's menu first.";
    if (me[8] != 1 || me[9] >= 12) return "Not in the middle of an action. Stand still for a moment.";
    return NULL;
}
int quick_can_load(void) {
#ifdef VERSION_F2
    if (1) return 0;
#endif
    return !g_stage && !lobby_seated() && !settings.original && (D_00306590[0] == 0 || (D_0048BF60[0] == 2 && func_001AF4D0() && !D_0048BF60[0x28]));
}

int quick_save(int slot) {
    static QuickFile f;
    char path[440], part[440];
    const time_t now = time(NULL);
    if (slot < 0 || slot >= QUICK_SLOTS || quick_can_save()) return 0;
    func_0034E1C0();
    memset(&f, 0, sizeof f);
    f.magic = MAGIC;
    f.size = sizeof f;
    memcpy(f.start, D_002F88B0, sizeof f.start);
    memcpy(f.game, D_002FAD60, sizeof f.game);
    f.start[0x20] = 1;                  /* go on */
    f.start[0x22] = 0;
    f.scenario = f.start[6];
    f.character = f.start[8];
    f.difficulty = f.start[2];
    f.room = D_00306590[0x1C] | D_00306590[0x1D] << 8;
    f.played = *(const int32_t *)(D_0048BF60 + 0x18);
    strftime(f.when, sizeof f.when, "%Y-%m-%d %H:%M:%S", localtime(&now));
    f.sum = sum_of(&f);
    /* a new file first: a full disk doesn't cost the old one */
    path_of(slot, path, sizeof path, ".sav");
    path_of(slot, part, sizeof part, ".new");
    make_dir(g_dir);
    FILE *out = fopen(part, "wb");
    int ok = out && fwrite(&f, 1, sizeof f, out) == sizeof f;
    if (out && fclose(out)) ok = 0;
    if (ok) {
        remove(path);
        ok = !rename(part, path);
    }
    if (!ok) {
        log_warn("quicksave: %s can't be written", path);
        return 0;
    }
    note_slot(slot, &f);
    log_info("quicksave: slot %d (scenario %d, room %d)", slot + 1, f.scenario + 1, f.room);
    return 1;
}

int quick_load(int slot) {
    if (slot < 0 || slot >= QUICK_SLOTS || !quick_can_load() || !read_slot(slot, &g_load)) return 0;
    g_stage = D_00306590[0] == 0 ? 2 : 1;
    log_info("quicksave: loading slot %d", slot + 1);
    return 1;
}

/* The game asks (playing.c, state 2): is the scenario to be left? */
int pc_quick_leave(void) {
    if (g_stage != 1) return 0;
    g_stage = 2;
    return 1;
}
/* The title asks (title.c): is there one to hand over to? Puts it where the game takes it from. */
int pc_quick_start(void) {
    if (g_stage != 2) return 0;
    g_stage = 0;
    memcpy(D_002F88B0, g_load.start, sizeof g_load.start);
    memcpy(D_002FAD60, g_load.game, sizeof g_load.game);
    return 1;
}
