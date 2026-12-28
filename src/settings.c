/* settings.txt: "name = value" lines, written by the options window. */
#include "settings.h"
#include "controller.h"
#include "improve.h"
#include "log.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Settings settings = {.volume = 100, .vibration = 100, .dead_zone = 12, .text_size = 100, .camera_mouse = 100, .camera_stick = 100, .camera_back = 100,
                     .crosshair = 1, .crosshair_size = 100, .improve = {[0 ... PC_IMPROVEMENTS - 1] = 1}};
static char g_path[260];
static const struct { const char *name; int *value; int most; } g_lines[] = {
    {"software renderer", &settings.software, 1},       {"resolution", &settings.resolution, 16},
    {"full screen", &settings.fullscreen, 1},           {"volume", &settings.volume, 100},
    {"quiet in the background", &settings.quiet_behind, 1}, {"confirm with the lower button", &settings.confirm_a, 1},
    {"vibration", &settings.vibration, 100},             {"stick dead zone", &settings.dead_zone, 60},
    {"text size", &settings.text_size, 150},             {"quicksave keys", &settings.quick_keys, 1},
    {"items and map pause", &settings.pages_pause, 1},
    {"third person", &settings.third_person, 1},        {"camera mouse", &settings.camera_mouse, 400},
    {"camera stick", &settings.camera_stick, 400},      {"camera upside down", &settings.camera_invert, 1},
    {"camera distance", &settings.camera_back, 150},    {"crosshair", &settings.crosshair, 2},
    {"crosshair size", &settings.crosshair_size, 300},  {"crosshair colour", &settings.crosshair_colour, 4},
    {"original game", &settings.original, 1},
};
#define LINES (sizeof g_lines / sizeof g_lines[0])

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
        int v = atoi(eq + 1);
        for (size_t i = 0; i < LINES; i++)
            if (strlen(g_lines[i].name) == n && !strncmp(line, g_lines[i].name, n) && v >= 0 && v <= g_lines[i].most) *g_lines[i].value = v;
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
    pad_map_save(f);
    fputs("# Improvements (all off while \"original game\" is 1):\n", f);
    for (int i = 0; i < PC_IMPROVEMENTS; i++) fprintf(f, "%s = %d\n", improvements[i].key, settings.improve[i]);
    fclose(f);
}
