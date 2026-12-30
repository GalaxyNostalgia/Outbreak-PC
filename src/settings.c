/* settings.txt: "name = value" lines, written by the options window. */
#include "settings.h"
#include "controller.h"
#include "improve.h"
#include "log.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NORMAL {.volume = 100, .vibration = 100, .dead_zone = 12, .text_size = 100, .camera_mouse = 100, .camera_stick = 100, .camera_back = 100, \
                .camera_side = 100, .camera_zoom = 100, .camera_lens = 52, .crosshair = 1, .crosshair_size = 100, .crosshair_own = 0xFF8C1A, \
                .crosshair_see = 90, .voice_volume = 100, .improve = {[0 ... PC_IMPROVEMENTS - 1] = 1}}
Settings settings = NORMAL;
const Settings settings_normal = NORMAL;
OnlineSettings online_settings = {.name = "Player", .server = "127.0.0.1"};
static char g_path[260];
static const struct { const char *name; int *value; int most, least; } g_lines[] = {
    {"software renderer", &settings.software, 1, 0},       {"resolution", &settings.resolution, 16, 0},
    {"full screen", &settings.fullscreen, 1, 0},           {"volume", &settings.volume, 100, 0},
    {"quiet in the background", &settings.quiet_behind, 1, 0}, {"confirm with the lower button", &settings.confirm_a, 1, 0},
    {"vibration", &settings.vibration, 100, 0},             {"stick dead zone", &settings.dead_zone, 60, 0},
    {"text size", &settings.text_size, 150, 0},             {"quicksave keys", &settings.quick_keys, 1, 0},
    {"items and map pause", &settings.pages_pause, 1, 0},
    {"third person", &settings.third_person, 1, 0},        {"camera mouse", &settings.camera_mouse, 400, 10},
    {"camera stick", &settings.camera_stick, 400, 10},      {"camera upside down", &settings.camera_invert, 1, 0},
    {"camera distance", &settings.camera_back, 150, 60}, {"crosshair", &settings.crosshair, 5, 0},
    {"crosshair size", &settings.crosshair_size, 300, 50}, {"crosshair colour", &settings.crosshair_colour, 5, 0},
    {"crosshair own colour", &settings.crosshair_own, 0xFFFFFF, 0}, {"crosshair opacity", &settings.crosshair_see, 100, 20},
    {"camera height", &settings.camera_height, 60, -60}, {"camera side", &settings.camera_side, 200, 0},
    {"camera left shoulder", &settings.camera_left, 1, 0}, {"camera zoom", &settings.camera_zoom, 140, 0},
    {"camera lens", &settings.camera_lens, 75, 40},
    {"voice chat", &settings.voice, 1, 0}, {"voice volume", &settings.voice_volume, 200, 0}, {"voices everywhere", &settings.voice_radio, 1, 0},
    {"original game", &settings.original, 1, 0},
};
#define LINES (sizeof g_lines / sizeof g_lines[0])

/* The value of the line "name = value" if it has this name. */
static int text_line(const char *line, size_t n, const char *name, const char *value, char *out, size_t size) {
    if (strlen(name) != n || strncmp(line, name, n)) return 0;
    while (*value == ' ') value++;
    size_t k = strcspn(value, "\r\n");
    if (k >= size) k = size - 1;
    memcpy(out, value, k);
    out[k] = 0;
    return 1;
}

void settings_load(const char *path) {
    char line[200];
    snprintf(g_path, sizeof g_path, "%s", path);
    FILE *f = fopen(path, "r");
    if (!f) return;
    while (fgets(line, sizeof line, f)) {
        char *eq = strchr(line, '=');
        if (line[0] == '#' || !eq) continue;
        size_t n = (size_t)(eq - line);
        while (n && line[n - 1] == ' ') n--;
        if (pad_map_line(line, n, eq + 1)) continue;
        if (text_line(line, n, "online name", eq + 1, online_settings.name, sizeof online_settings.name)) continue;
        if (text_line(line, n, "online server", eq + 1, online_settings.server, sizeof online_settings.server)) continue;
        if (text_line(line, n, "online password", eq + 1, online_settings.password, sizeof online_settings.password)) continue;
        if (n == 9 && !strncmp(line, "online id", 9)) online_settings.id = atoi(eq + 1) & 0x3FFFFFFF;
        int v = atoi(eq + 1);
        for (size_t i = 0; i < LINES; i++)
            if (strlen(g_lines[i].name) == n && !strncmp(line, g_lines[i].name, n) && v >= g_lines[i].least && v <= g_lines[i].most) *g_lines[i].value = v;
        for (int i = 0; i < PC_IMPROVEMENTS; i++)
            if (strlen(improvements[i].key) == n && !strncmp(line, improvements[i].key, n)) settings.improve[i] = v != 0;
    }
    fclose(f);
}

void settings_save(void) {
    if (!g_path[0]) return;
    FILE *f = fopen(g_path, "w");
    if (!f) {
        log_warn("settings: can't write %s", g_path);
        return;
    }
    fputs("# Written by the game's options window (F1). 1: yes, 0: no. Resolution 0: the window's, 1: the original's, 2 and up: times that.\n", f);
    for (size_t i = 0; i < LINES; i++) fprintf(f, "%s = %d\n", g_lines[i].name, *g_lines[i].value);
    fprintf(f, "online name = %s\nonline server = %s\nonline password = %s\nonline id = %d\n", online_settings.name, online_settings.server, online_settings.password, online_settings.id);
    pad_map_save(f);
    fputs("# Improvements (all off while \"original game\" is 1):\n", f);
    for (int i = 0; i < PC_IMPROVEMENTS; i++) fprintf(f, "%s = %d\n", improvements[i].key, settings.improve[i]);
    fclose(f);
}
