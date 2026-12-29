/* Controllers (Sony libpad2 + libdbc) for the PC port.
 *
 * Port 1 has a DualShock 2. It is played with the keyboard or any gamepad SDL knows (mapped the way a
 * PS2 pad's buttons sit on an Xbox-style pad), and for tests `--input` presses buttons on given
 * v-blanks. libpad2 hands the game the PS2's raw report: two bytes of buttons (active low), the
 * sticks, and the twelve pressure bytes.
 *
 * The keyboard and the mouse are in keys.c.
 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef HAVE_SDL2
#include <SDL.h>
#endif
#include "libpad2.h"
#include "log.h"
#include "options.h"
#include "remote.h"
#include "controller.h"
#include "keys.h"
#include "pad_bits.h"
#include "settings.h"
#include "thirdperson.h"

static const struct { const char *name; uint16_t bit; } g_names[] = {
    {"SELECT", BTN_SELECT}, {"L3", BTN_L3}, {"R3", BTN_R3}, {"START", BTN_START}, {"UP", BTN_UP},
    {"RIGHT", BTN_RIGHT}, {"DOWN", BTN_DOWN}, {"LEFT", BTN_LEFT}, {"L2", BTN_L2}, {"R2", BTN_R2},
    {"L1", BTN_L1}, {"R1", BTN_R1}, {"TRIANGLE", BTN_TRIANGLE}, {"CIRCLE", BTN_CIRCLE},
    {"CROSS", BTN_CROSS}, {"SQUARE", BTN_SQUARE},
};

/* --input "START@1500,CROSS@1600+10": button presses on v-blanks (+frames held, default 6) */
#define MAX_SCRIPT 2048
static struct { uint16_t bit; uint32_t from, to; } g_script[MAX_SCRIPT];
static int g_nscript;
extern uint32_t pc_vblank_count;

void pc_pad_script(const char *spec) {
    static char buf[32768];
    snprintf(buf, sizeof buf, "%s", spec);
    for (char *tok = strtok(buf, ","); tok && g_nscript < MAX_SCRIPT; tok = strtok(NULL, ",")) {
        char name[32];
        unsigned at = 0, len = 6;
        if (sscanf(tok, "%31[A-Z0-9]@%u+%u", name, &at, &len) < 2) {
            log_warn("pad: can't read input \"%s\"", tok);
            continue;
        }
        for (size_t i = 0; i < sizeof g_names / sizeof g_names[0]; i++)
            if (!strcmp(name, g_names[i].name)) {
                g_script[g_nscript].bit = g_names[i].bit;
                g_script[g_nscript].from = at;
                g_script[g_nscript].to = at + len;
                g_nscript++;
            }
    }
}

#ifdef HAVE_SDL2
/* Every controller is open; the one whose button was pressed last is played with. */
#define MAX_PADS 8
static SDL_GameController *g_pads[MAX_PADS], *g_pad;
static char g_unknown[128];             /* a controller SDL can't read */
static uint32_t g_motor_until;          /* SDL's clock: the motors have to be told again by then */
static uint8_t g_motor[2];              /* small: on or off, large: 0-255 */

static void rumble(int small, int large, uint32_t ms) {
    /* the DualShock 2's small motor has one speed, a sharp buzz; its large one starts to turn at about a quarter */
    if (g_pad) SDL_GameControllerRumble(g_pad, (Uint16)(large * 257 * settings.vibration / 100), (Uint16)((small ? 0xB000 : 0) * settings.vibration / 100), ms);
}
static void motors(void) {
    if (!g_motor[0] && !g_motor[1]) return;
    if ((int32_t)(SDL_GetTicks() - g_motor_until) < 0) return;
    rumble(g_motor[0], g_motor[1], 1000);
    g_motor_until = SDL_GetTicks() + 500;
}

static void use_pad(SDL_GameController *p) {
    if (p == g_pad) return;
    if (g_pad) SDL_GameControllerRumble(g_pad, 0, 0, 0);
    g_pad = p;
    if (p) log_info("pad: %s", SDL_GameControllerName(p));
}

void pc_pad_sdl_event(const void *ev) {
    const SDL_Event *e = ev;
    if (e->type == SDL_JOYDEVICEADDED && !SDL_IsGameController(e->jdevice.which)) {
        char id[40];
        const char *name = SDL_JoystickNameForIndex(e->jdevice.which);
        SDL_JoystickGetGUIDString(SDL_JoystickGetDeviceGUID(e->jdevice.which), id, sizeof id);
        snprintf(g_unknown, sizeof g_unknown, "%s (%s)", name ? name : "?", id);
        log_warn("pad: %s: no mapping for this one; a gamecontrollerdb.txt beside the program may have it", g_unknown);
    } else if (e->type == SDL_CONTROLLERDEVICEADDED) {
        SDL_GameController *p = SDL_GameControllerOpen(e->cdevice.which);
        int at = -1;
        for (int i = 0; p && i < MAX_PADS; i++) {
            if (g_pads[i] == p) {               /* open already */
                SDL_GameControllerClose(p);
                p = NULL;
            } else if (!g_pads[i] && at < 0) {
                at = i;
            }
        }
        if (p && at < 0) SDL_GameControllerClose(p);
        else if (p) g_pads[at] = p;
        if (p && at >= 0 && !g_pad) use_pad(p);
    } else if (e->type == SDL_CONTROLLERDEVICEREMOVED) {
        SDL_GameController *left = NULL;
        for (int i = 0; i < MAX_PADS; i++) {
            if (!g_pads[i]) continue;
            if (SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(g_pads[i])) == e->cdevice.which) {
                if (g_pad == g_pads[i]) g_pad = NULL;
                SDL_GameControllerClose(g_pads[i]);
                g_pads[i] = NULL;
            } else {
                left = g_pads[i];
            }
        }
        if (!g_pad) use_pad(left);
    } else if (e->type == SDL_CONTROLLERBUTTONDOWN) {
        SDL_GameController *p = SDL_GameControllerFromInstanceID(e->cbutton.which);
        if (p) use_pad(p);
    }
    switch (e->type) {
    case SDL_KEYDOWN:
        if (!e->key.repeat && !(e->key.keysym.mod & KMOD_ALT && e->key.keysym.scancode == SDL_SCANCODE_TAB))
            keys_event(e->key.keysym.scancode, 1, pc_vblank_count);
        break;
    case SDL_KEYUP: keys_event(e->key.keysym.scancode, 0, pc_vblank_count); break;
    case SDL_MOUSEBUTTONDOWN:
    case SDL_MOUSEBUTTONUP: {
        static const int which[] = {-1, KEY_MOUSE_LEFT, KEY_MOUSE_MIDDLE, KEY_MOUSE_RIGHT, KEY_MOUSE_BACK, KEY_MOUSE_FORWARD};
        if (e->button.button < sizeof which / sizeof which[0])
            keys_event(which[e->button.button], e->type == SDL_MOUSEBUTTONDOWN, pc_vblank_count);
        break;
    }
    case SDL_MOUSEWHEEL:
        if (e->wheel.y) {
            int key = e->wheel.y > 0 ? KEY_WHEEL_UP : KEY_WHEEL_DOWN;
            keys_event(key, 1, pc_vblank_count);
            keys_event(key, 0, pc_vblank_count);
        }
        break;
    case SDL_WINDOWEVENT:
        if (e->window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
            keys_release_all();
            pc_pad_quiet();
        }
        break;
    default: break;
    }
}

const char *pc_pad_name(void) { return g_pad ? SDL_GameControllerName(g_pad) : NULL; }
int pc_pad_is_sony(void) {
    if (!g_pad) return 0;
    const SDL_GameControllerType t = SDL_GameControllerGetType(g_pad);
    return t == SDL_CONTROLLER_TYPE_PS3 || t == SDL_CONTROLLER_TYPE_PS4 || t == SDL_CONTROLLER_TYPE_PS5;
}
const char *pc_pad_unknown(void) { return g_unknown[0] ? g_unknown : NULL; }
int pc_pad_can_rumble(void) { return g_pad && SDL_GameControllerHasRumble(g_pad); }
void pc_pad_rumble_test(void) { rumble(1, 200, 400); }
void pc_pad_quiet(void) {
    if (g_motor[0] || g_motor[1]) rumble(0, 0, 0);
    g_motor[0] = g_motor[1] = 0;
}

static int held(int button) {
    if (button == PADIN_LT) return SDL_GameControllerGetAxis(g_pad, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 12000;
    if (button == PADIN_RT) return SDL_GameControllerGetAxis(g_pad, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 12000;
    return button >= 0 && SDL_GameControllerGetButton(g_pad, (SDL_GameControllerButton)button);
}

static void stick_of(SDL_GameControllerAxis ax, uint8_t *out) {
    const int x = SDL_GameControllerGetAxis(g_pad, ax), y = SDL_GameControllerGetAxis(g_pad, ax + 1);
    pad_stick(x, y, settings.original ? 0 : settings.dead_zone, out);
}
#else
void pc_pad_sdl_event(const void *ev) { (void)ev; }
void pc_pad_quiet(void) {}
#endif

/* A stick (-32768..32767 each way) as the PS2's two bytes. The game takes 40 of 128 off each way for itself (padread.c), so that a stick
 * pushed a little beside straight up counts as straight up, and the first third does nothing. With `dead` (percent of the way) our own
 * round one comes first, and what is left is put beyond the game's: it then gets every angle, from there on. 0: as the stick is. */
void pad_stick(int x, int y, int dead, uint8_t out[2]) {
    if (dead <= 0) {
        out[0] = (uint8_t)((x + 32768) >> 8);
        out[1] = (uint8_t)((y + 32768) >> 8);
        return;
    }
    const double far = sqrt((double)x * x + (double)y * y) / 32767.0, d = dead / 100.0;
    out[0] = out[1] = 0x80;
    if (far <= d) return;
    const double push = (far < 1 ? far - d : 1 - d) / (1 - d) / far / 32767.0;     /* 0..1 along the stick's way */
    const int v[2] = {x, y};
    for (int i = 0; i < 2; i++) {
        const double part = v[i] * push;                /* -1..1 */
        const int step = (int)(fabs(part) * 87.0 + 0.5);
        if (step) out[i] = (uint8_t)(part < 0 ? 87 - step : 168 + step);
    }
}

/* The options window closes: what is held on the pad since then doesn't count until it is let go. */
static uint16_t g_ignore;
void pc_pad_wait_release(void) {
    g_ignore = 0xFFFF;
    keys_release_all();
}

#ifdef HAVE_SDL2
static const uint16_t bits[16] = {BTN_CIRCLE, BTN_CROSS, BTN_SQUARE, BTN_TRIANGLE, BTN_R1, BTN_R2, BTN_L1, BTN_L2,
                                  BTN_START, BTN_SELECT, BTN_R3, BTN_L3, BTN_UP, BTN_DOWN, BTN_LEFT, BTN_RIGHT};
#endif

/* The pad now: buttons (1 = pressed) and sticks rx, ry, lx, ly. */
static void pad_poll(uint16_t *buttons, uint8_t stick[4]) {
    uint16_t b = 0;
    int by_pad = 0;             /* the controller holds an aim button */
    stick[0] = stick[1] = stick[2] = stick[3] = 0x80;
#ifdef HAVE_SDL2
    if (options_open()) {       /* (online the match goes on behind the window: nobody is to run into a wall meanwhile) */
        g_ignore = 0xFFFF;
        *buttons = 0;
        return;
    }
#endif
    for (int i = 0; i < g_nscript; i++)
        if (pc_vblank_count >= g_script[i].from && pc_vblank_count < g_script[i].to) b |= g_script[i].bit;
#ifdef HAVE_SDL2
    if (SDL_WasInit(SDL_INIT_VIDEO)) {
        if (g_pad) {
            for (int i = 0; i < 16; i++)
                if (held(pad_map[i])) b |= bits[i];
            if (settings.confirm_a && !(b & BTN_CROSS) != !(b & BTN_CIRCLE)) b ^= BTN_CROSS | BTN_CIRCLE;
            stick_of(SDL_CONTROLLER_AXIS_RIGHTX, stick);
            stick_of(SDL_CONTROLLER_AXIS_LEFTX, stick + 2);
            if (camera3_turns() && !(b & BTN_L2)) {
                /* third person: this stick turns the camera, and the four calls are on the d-pad; with L2 held it is as in the original */
                camera3_stick(stick);
                stick[0] = b & BTN_LEFT ? 0 : b & BTN_RIGHT ? 0xFF : 0x80;
                stick[1] = b & BTN_UP ? 0 : b & BTN_DOWN ? 0xFF : 0x80;
                b &= (uint16_t)~(BTN_UP | BTN_DOWN | BTN_LEFT | BTN_RIGHT);
            }
            /* what keys.c does out of several buttons */
            static int was[2];
            for (int i = 0; i < 2; i++) {
                const int now = held(pad_map[PADDO_TURN + i]);
                if (now != was[i]) keys_event(KEY_PAD_TURN + i, was[i] = now, pc_vblank_count);
            }
            if (b & (BTN_R1 | BTN_R2)) by_pad = 1;
            motors();
            g_ignore &= b;
            b &= (uint16_t)~g_ignore;
        }
    }
#endif
    keys_read(pc_vblank_count, &b, stick);
    if (by_pad || b & (BTN_R1 | BTN_R2)) camera3_by_pad(by_pad);
#ifdef OUTBREAK_REMOTE
    b |= pc_remote_buttons;
    if (pc_remote_stick[2] != 0x80 || pc_remote_stick[3] != 0x80) memcpy(stick, pc_remote_stick, 4);
#endif
    *buttons = b;
}

s32 sceDbcInit(void) { return 1; }
s32 sceDbcEnd(void) { return 1; }
s32 scePad2Init(s32 mode) {
#ifdef HAVE_SDL2
    if (SDL_WasInit(SDL_INIT_VIDEO)) {
        /* Sony's pads need their full reports for the motors over Bluetooth */
        SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_PS4_RUMBLE, "1");
        SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_PS5_RUMBLE, "1");
        SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER);
        const int n = SDL_GameControllerAddMappingsFromFile("gamecontrollerdb.txt");
        if (n > 0) log_info("pad: %d mappings from gamecontrollerdb.txt", n);
        keys_load("controls.txt");
    }
#endif
    return 1;
}
s32 scePad2End(void) { return 1; }

static int g_sockets;
static int g_socket_port[8];

s32 scePad2CreateSocket(scePad2SocketParam *param, void *buffer) {
    log_info("pad: socket for port %d slot %d", param->port, param->slot);
    if (g_sockets >= 8) return -1;
    g_socket_port[g_sockets] = param->port;
    return g_sockets++;
}

s32 scePad2DeleteSocket(s32 socket) { return 1; }

/* 1: a pad is connected and stable (port 1 only) */
s32 scePad2GetState(s32 socket) {
    return socket >= 0 && socket < g_sockets && g_socket_port[socket] == 0 ? 1 : 0;
}

/* A DualShock 2: digital buttons, both sticks and pressure-sensitive buttons */
s32 scePad2GetButtonProfile(s32 socket, u8 *profile) {
    if (scePad2GetState(socket) != 1) return -1;
    profile[0] = profile[1] = profile[2] = profile[3] = 0xFF;
    return 4;
}

s32 scePad2Read(s32 socket, void *data) {
    u8 *d = data;
    uint16_t b;
    uint8_t stick[4];
    if (scePad2GetState(socket) != 1) return -1;
    pad_poll(&b, stick);
    memset(d, 0, 0x20);
    d[0] = (u8)~(b >> 8);
    d[1] = (u8)~b;
    memcpy(d + 2, stick, 4);
    /* pressure: right, left, up, down, triangle, circle, cross, square, L1, R1, L2, R2 */
    static const uint16_t order[12] = {BTN_RIGHT, BTN_LEFT, BTN_UP, BTN_DOWN, BTN_TRIANGLE, BTN_CIRCLE,
                                       BTN_CROSS, BTN_SQUARE, BTN_L1, BTN_R1, BTN_L2, BTN_R2};
    for (int i = 0; i < 12; i++) d[6 + i] = (b & order[i]) ? 0xFF : 0;
    return 18;
}

/* libdbc: the motors. The pad says it has two; without a controller nothing shakes. */
s32 func_00189308(s32 socket, u8 *info) {
    if (scePad2GetState(socket) != 1) return -1;
    info[0] = 2;
    return 0;
}

/* Bit 0: the small motor, the eight above: the large one's strength (vibe.c func_001B8F10). */
s32 func_00189388(s32 socket, s32 n, u8 *mode, s32 len, u8 *data) {
    const int small = data[0] & 1, large = len > 1 ? (data[0] | data[1] << 8) >> 1 & 0xFF : 0;
#ifdef HAVE_SDL2
    if (small != g_motor[0] || large != g_motor[1]) {
        g_motor[0] = (uint8_t)small;
        g_motor[1] = (uint8_t)large;
        if (small || large) g_motor_until = SDL_GetTicks();     /* at the next reading */
        else rumble(0, 0, 0);
    }
#endif
    if (getenv("OUTBREAK_TRACE_PAD")) log_info("pad: motors %d %d at %u", small, large, pc_vblank_count);
    return 1;
}
