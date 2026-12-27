/* The controller code (src/pad.c, padmap.c, settings.c, keys.c) against controllers that SDL makes up: no hardware needed.
 * sh tools/dev/padtest.sh */
#include <SDL.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "controller.h"
#include "improve.h"
#include "keys.h"
#include "pad_bits.h"
#include "settings.h"

typedef int s32;
typedef unsigned char u8;
uint32_t pc_vblank_count;
int8_t D_0048BF60[0x100] = {2};
uint8_t game__D_00720BE0[16], D_00476DD0[0x5000], D_00306590[64];
uint32_t D_002168C0[6][3] = {{0x100, 0x10, 0x20}};
const Improvement improvements[PC_IMPROVEMENTS] = {{"a", 0, "a", ""}, {"b", 0, "b", ""}, {"c", 0, "c", ""}, {"d", 0, "d", ""}, {"e", 0, "e", ""}, {"f", 0, "f", ""}, {"g", 0, "g", ""}};
void log_info(const char *f, ...) { va_list a; va_start(a, f); vprintf(f, a); puts(""); va_end(a); }
void log_warn(const char *f, ...) { va_list a; va_start(a, f); vprintf(f, a); puts(""); va_end(a); }
void pc_pad_sdl_event(const void *);
void pc_pad_wait_release(void);
s32 scePad2Init(s32), scePad2CreateSocket(void *, void *), scePad2Read(s32, void *), func_00189308(s32, u8 *), func_00189388(s32, s32, u8 *, s32, u8 *);

static int low, high, told, bad;
static int SDLCALL rumbled(void *u, Uint16 l, Uint16 h) { low = l; high = h; told++; return 0; }
#define CHECK(x) do { if (!(x)) { bad++; printf("line %d: %s\n", __LINE__, #x); } } while (0)

static SDL_Joystick *joy[2];
static int add(int i, const char *name) {
    SDL_VirtualJoystickDesc d;
    SDL_zero(d);
    d.version = SDL_VIRTUAL_JOYSTICK_DESC_VERSION;
    d.type = SDL_JOYSTICK_TYPE_GAMECONTROLLER;
    d.naxes = 6; d.nbuttons = 21; d.name = name; d.Rumble = rumbled;
    d.vendor_id = i ? 0x54c : 0x45e; d.product_id = i ? 0xce6 : 0x28e;
    const int n = SDL_JoystickAttachVirtualEx(&d);
    if (n < 0) printf("attach: %s\n", SDL_GetError());
    joy[i] = SDL_JoystickOpen(n);
    SDL_JoystickSetVirtualAxis(joy[i], 4, -32768);
    SDL_JoystickSetVirtualAxis(joy[i], 5, -32768);
    return n;
}
static u8 d[32];
static int now(void) {          /* the PS2's buttons */
    SDL_Event e;
    pc_vblank_count += 2;
    SDL_JoystickUpdate();
    while (SDL_PollEvent(&e)) pc_pad_sdl_event(&e);
    scePad2Read(0, d);
    return (u8)~d[0] << 8 | (u8)~d[1];
}
static void stick(int x, int y) { SDL_JoystickSetVirtualAxis(joy[0], 0, (Sint16)x); SDL_JoystickSetVirtualAxis(joy[0], 1, (Sint16)y); now(); }
static double gx, gy;           /* what the game makes of it (padread.c func_001A5880) */
static void game(void) {
    for (int i = 0; i < 2; i++) {
        double f = d[4 + i];
        f = f < 128 ? fmin(f, 87) - 87 : fmax(f - 168, 0);
        *(i ? &gy : &gx) = f / 87;
    }
}

int main(void) {
    int sock[4] = {0};
    u8 info[4], mode = 3, m[2];
    SDL_SetHint(SDL_HINT_VIDEODRIVER, "dummy");
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    SDL_Init(SDL_INIT_VIDEO);
    remove("padtest-settings.txt");
    settings_load("padtest-settings.txt");
    scePad2Init(0);
    scePad2CreateSocket(sock, 0);
    CHECK(func_00189308(0, info) >= 0 && (info[0] & 3));
    CHECK(now() == 0);
    m[0] = 1; m[1] = 0; func_00189388(0, 1, &mode, 2, m); now();        /* no controller: nothing happens */
    m[0] = 0; func_00189388(0, 1, &mode, 2, m);
    add(0, "One");
    CHECK(now() == 0 && pc_pad_name());
    /* buttons */
    static const int want[16] = {BTN_CROSS, BTN_CIRCLE, BTN_SQUARE, BTN_TRIANGLE, BTN_SELECT, 0, BTN_START, BTN_L3, BTN_R3, BTN_L1, BTN_R1, BTN_UP, BTN_DOWN, BTN_LEFT, BTN_RIGHT, 0};
    for (int i = 0; i < 16; i++) {
        SDL_JoystickSetVirtualButton(joy[0], i, 1);
        const int got = now();
        if (got != want[i]) bad++, printf("button %d gives %04x, not %04x\n", i, got, want[i]);
        SDL_JoystickSetVirtualButton(joy[0], i, 0);
        CHECK(now() == 0);
    }
    SDL_JoystickSetVirtualAxis(joy[0], 4, 32767); CHECK(now() == BTN_L2); SDL_JoystickSetVirtualAxis(joy[0], 4, -32768);
    SDL_JoystickSetVirtualAxis(joy[0], 5, 32767); CHECK(now() == BTN_R2); SDL_JoystickSetVirtualAxis(joy[0], 5, -32768); now();
    settings.confirm_a = 1;
    SDL_JoystickSetVirtualButton(joy[0], 0, 1); CHECK(now() == BTN_CIRCLE); SDL_JoystickSetVirtualButton(joy[0], 0, 0); now();
    settings.confirm_a = 0;
    /* own buttons, kept */
    pad_map_bind(PADDO_R1, PADIN_LT);
    CHECK(pad_map[PADDO_L2] == 10);
    pad_map_bind(PADDO_TURN, 7);
    CHECK(pad_map[PADDO_L3] == -1);
    settings.dead_zone = 20;
    settings_save();
    pad_map_defaults();
    settings.dead_zone = 0;
    settings_load("padtest-settings.txt");
    CHECK(pad_map[PADDO_R1] == PADIN_LT && pad_map[PADDO_L2] == 10 && pad_map[PADDO_L3] == -1 && pad_map[PADDO_TURN] == 7 && settings.dead_zone == 20);
    SDL_JoystickSetVirtualAxis(joy[0], 4, 32767); CHECK(now() == BTN_R1); SDL_JoystickSetVirtualAxis(joy[0], 4, -32768); now();
    SDL_JoystickSetVirtualButton(joy[0], 7, 1);
    int saw = 0;
    for (int i = 0; i < 20; i++) saw |= now();
    CHECK(saw == (BTN_DOWN | BTN_CROSS));                               /* the quick turn */
    SDL_JoystickSetVirtualButton(joy[0], 7, 0);
    for (int i = 0; i < 20; i++) saw = now();
    CHECK(saw == 0);
    pad_map_defaults();
    /* the stick: every angle comes out as it went in, nothing below the dead zone, all of it at the rim */
    settings.dead_zone = 12;
    double worst = 0, before = 0;
    for (int a = 0; a < 360; a++) {
        const double r = a * M_PI / 180;
        stick((int)(cos(r) * 32767 * .6), (int)(sin(r) * 32767 * .6)); game();
        double off = fabs(remainder(atan2(gy, gx) - r, 2 * M_PI)) * 180 / M_PI;
        if (off > worst) worst = off;
        stick((int)(cos(r) * 32767 * .11), (int)(sin(r) * 32767 * .11)); game();
        CHECK(gx == 0 && gy == 0);
        stick((int)(cos(r) * 32767), (int)(sin(r) * 32767)); game();
        CHECK(hypot(gx, gy) > .97);
        settings.original = 1;
        stick((int)(cos(r) * 32767 * .6), (int)(sin(r) * 32767 * .6)); game();
        settings.original = 0;
        off = fabs(remainder(atan2(gy, gx) - r, 2 * M_PI)) * 180 / M_PI;
        if (off > before) before = off;
    }
    printf("stick pushed 60%%: at most %.1f degrees off (as on the PS2: %.1f)\n", worst, before);
    CHECK(worst < 1.5);
    stick(0, 0);
    CHECK(d[2] == 0x80 && d[3] == 0x80 && d[4] == 0x80 && d[5] == 0x80);
    /* the motors */
    CHECK(pc_pad_can_rumble());
    told = 0;
    m[0] = 255 << 1 & 0xFF; m[1] = 255 >> 7; func_00189388(0, 1, &mode, 2, m); now();
    CHECK(low == 65535 && high == 0 && told == 1);
    now(); CHECK(told == 1);
    for (int i = 0; i < 100; i++) SDL_Delay(16), now();                 /* goes on as long as the game wants it */
    CHECK(low == 65535);
    SDL_Delay(1200); SDL_JoystickUpdate(); CHECK(low == 0);             /* and stops if the game hangs */
    m[0] = 0; m[1] = 0; func_00189388(0, 1, &mode, 2, m); now();
    m[0] = 1; m[1] = 0; func_00189388(0, 1, &mode, 2, m); now(); CHECK(low == 0 && high > 0);
    m[0] = 0; func_00189388(0, 1, &mode, 2, m); CHECK(low == 0 && high == 0);
    settings.vibration = 50; m[0] = 255 << 1 & 0xFF; m[1] = 1; func_00189388(0, 1, &mode, 2, m); now(); CHECK(low > 32000 && low < 33500);
    pc_pad_quiet(); CHECK(low == 0);
    /* two controllers, one taken away */
    const int n = add(1, "Two");
    now();
    CHECK(!strcmp(pad_button_name(0), "A"));
    SDL_JoystickSetVirtualButton(joy[1], 1, 1); CHECK(now() == BTN_CIRCLE);
    printf("now %s, its buttons %s\n", pc_pad_name(), pad_button_name(1));
    SDL_JoystickSetVirtualButton(joy[1], 1, 0); now();
    /* held while the options window closes: doesn't count until let go */
    SDL_JoystickSetVirtualButton(joy[1], 1, 1); pc_pad_wait_release(); CHECK(now() == 0);
    SDL_JoystickSetVirtualButton(joy[1], 1, 0); now(); SDL_JoystickSetVirtualButton(joy[1], 1, 1); CHECK(now() == BTN_CIRCLE);
    SDL_JoystickSetVirtualButton(joy[1], 1, 0); now();
    SDL_JoystickDetachVirtual(n); now();
    SDL_JoystickSetVirtualButton(joy[0], 1, 1); CHECK(now() == BTN_CIRCLE);
    remove("padtest-settings.txt");
    puts(bad ? "FAILED" : "all right");
    return bad != 0;
}
