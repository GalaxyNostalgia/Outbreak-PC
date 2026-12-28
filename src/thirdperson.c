/* The third-person camera (offline): behind our own character's shoulder instead of the room's fixed cameras, aiming with a crosshair.
 *
 * The game goes on picking its fixed camera, whose zone we are in (roomcams.c func_0058E7B0): that one brings the lights and the room's
 * switches. Then pc_camera_step puts its own place and direction in the camera, so everything that asks for it (walking, sounds, what
 * faces the camera, the shadows) has the new one. Close-ups, scenes, messages with a camera of their own and cameras that a script
 * holds don't come through there and stay the game's.
 */
#include "thirdperson.h"
#include "pcport.h"
#include "settings.h"

#include <math.h>
#include <stdint.h>
#include <stdlib.h>

#define TURN 6.28318531f
typedef struct { float x, y, z; } V3;
extern uint32_t pc_vblank_count;
extern uint8_t D_00306590[];                    /* Options: [0x1C] the room */
extern int8_t D_0048BF60[];                     /* GameState */
extern uint8_t game__D_00720BE0[];              /* the item page and the map: [4] which is up */
extern uint8_t D_00476DD0[];                    /* the characters */
#define CHARACTER 0x10E0
int32_t func_001AF4D0(void);                    /* offline */
int32_t func_005494C0(const float *from, const float *to, float *hit, float *normal, int32_t mask, int32_t skip, int32_t *kind);   /* the nearest wall between two points (collision.c) */

/* How it stands: to the side of the neck, above it, behind it, and the lens (degrees). */
typedef struct { float side, up, back, fov; } Stand;
static const Stand g_walking = {42, 14, 200, 52}, g_aiming = {44, 14, 105, 42};

struct Camera3 {
    uint32_t last;              /* v-blank of the last step that was ours */
    int room;
    float turned, last_yaw, last_pitch; /* in this step */
    int steps;                  /* since it began or came into this room */
    float yaw, pitch;           /* radians; yaw 0 looks along +z, as the game's headings do; pitch up */
    Stand now;
    float eye;                  /* how high the eyes are over the feet, slowly */
    float squeezed;             /* 0-1: how much of the way back is free, at once shorter, slowly longer */
    float high;                 /* 0-1: his back is at a wall: over his head, looking down */
    int left;                   /* over the other shoulder: there is no room at this one */
    V3 at, ahead;               /* this step's camera */
} camera3_state;
#define g camera3_state

int camera3_can(void) { return !settings.original && func_001AF4D0(); }
int camera3_active(void) { return settings.third_person && g.last && pc_vblank_count - g.last < 6; }
int camera3_steady(void) { return camera3_active() && g.steps > 2; }
int camera3_quick(void) { return camera3_active() && g.turned > .125f; }
/* No menu is up that wants the stick or the mouse for itself. */
int camera3_turns(void) { return camera3_active() && !D_0048BF60[0xC4] && !game__D_00720BE0[4]; }
void camera3_toggle(void) {
    if (!camera3_can()) return;
    settings.third_person = !settings.third_person;
    settings_save();
}

static const uint8_t *me(void) { return D_00476DD0 + (D_0048BF60[0x1D] & 3) * CHARACTER; }
/* The weapon is up or coming up (action 2, its kinds that aim, fire or bring it up again). */
static int aims(void) {
    const uint8_t *act = me() + 8;
    return act[0] == 2 && act[1] < 0x14 && act[1] != 7;
}
int camera3_crosshair(void) { return camera3_active() && settings.crosshair && aims(); }

static float around(float a) { return a - TURN * floorf(a / TURN + .5f); }       /* -pi to pi */
static float heading(short a) { return (float)a * (TURN / 65536); }
static void turn(float yaw, float pitch) {
    g.yaw = around(g.yaw + yaw);
    g.pitch += settings.camera_invert ? -pitch : pitch;
    if (g.pitch > .75f) g.pitch = .75f;
    if (g.pitch < -.95f) g.pitch = -.95f;
}

void camera3_mouse(int dx, int dy) {
    if (!camera3_turns()) return;
    const float k = .0022f * (float)settings.camera_mouse / 100 * (g.now.fov / g_walking.fov);
    turn(-(float)dx * k, -(float)dy * k);
}
void camera3_stick(const unsigned char stick[2]) {
    static uint32_t last;
    float dt = (float)(pc_vblank_count - last) / 60;
    last = pc_vblank_count;
    if (dt > .05f) dt = .05f;
    float x = ((float)stick[0] - 128) / 127, y = ((float)stick[1] - 128) / 127;
    const float far = sqrtf(x * x + y * y);
    if (far < .3f || !camera3_turns()) return;
    const float k = (far < 1 ? (far - .3f) / .7f : 1) / far;     /* the first third is nothing; then slowly, and quicker toward the end */
    x *= k * k * far, y *= k * k * far;
    const float speed = 3.1f * dt * (float)settings.camera_stick / 100 * (g.now.fov / g_walking.fov);
    turn(-x * speed, -y * speed * .7f);
}

static float dist(V3 a, V3 b) { return sqrtf((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z)); }
static V3 along(V3 a, V3 d, float t) { return (V3){a.x + d.x * t, a.y + d.y * t, a.z + d.z * t}; }
#define SEEN 0x24FFFF           /* the triangles that block the view, as for the characters' own eyes, and those that stop the enemies: shut doors */

/* How far one gets from a along d (its length is 1), up to len, and stays gap away from the walls. */
static float reach(V3 a, V3 d, float len, float gap) {
    V3 hit, n, far = along(a, d, len + gap);
    int32_t kind;
    if (!func_005494C0(&a.x, &far.x, &hit.x, &n.x, SEEN, 0, &kind)) return len;
    const float t = dist(a, hit) - gap;
    return t < 0 ? 0 : t > len ? len : t;
}
/* The same for a small ball: the picture's corners are beside the line. */
static float reach_ball(V3 a, V3 d, V3 right, V3 up, float len) {
    static const float at[5][2] = {{0, 0}, {-11, -8}, {11, -8}, {-11, 8}, {11, 8}};
    float best = len;
    for (int i = 0; i < 5; i++) {
        V3 b = along(along(a, right, at[i][0]), up, at[i][1]);
        const float t = reach(b, d, best, 9);
        if (t < best) best = t;
    }
    return best;
}

static float slowly(float a, float b, float k) { return a + (b - a) * k; }

/* Once a step (30 a second), when the game would show one of the room's cameras. */
int pc_camera_step(const float *feet, const float *eyes, float *pos, float *target, float *fov, int *roll) {
    static int spin = -1;                       /* tests: OUTBREAK_SPIN=n: third person, turning n degrees a step */
    if (spin < 0) spin = getenv("OUTBREAK_SPIN") ? atoi(getenv("OUTBREAK_SPIN")) : 0;
    if (spin) settings.third_person = 1, turn((float)spin * TURN / 360, 0);
    if (!settings.third_person || !camera3_can()) return 0;
    const uint8_t *o = me();
    const int room = D_00306590[0x1C] | D_00306590[0x1D] << 8;
    const float up_now = eyes[1] - feet[1];
    const int fresh = !g.last || room != g.room || pc_vblank_count - g.last > 40;
    if (fresh) {                /* behind him, whichever way he looks */
        g.yaw = heading(*(const int16_t *)(o + 0x92));
        g.pitch = -.08f;
        g.now = g_walking;
        g.steps = 0;
        g.eye = up_now;
        g.squeezed = 1;
        g.left = 0;
        g.high = 0;
    }
    g.room = room;
    g.steps++;
    g.turned = fabsf(around(g.yaw - g.last_yaw)) + fabsf(g.pitch - g.last_pitch);
    g.last_yaw = g.yaw, g.last_pitch = g.pitch;
    g.last = pc_vblank_count ? pc_vblank_count : 1;
    const Stand *want = aims() ? &g_aiming : &g_walking;
    g.now.side = slowly(g.now.side, want->side, .3f);
    g.now.up = slowly(g.now.up, want->up, .3f);
    g.now.back = slowly(g.now.back, want->back * (float)settings.camera_back / 100, .3f);
    g.now.fov = slowly(g.now.fov, want->fov, .3f);
    g.eye = slowly(g.eye, up_now, .2f);

    const float dip = aims() ? 0 : .55f * g.high, pitch = g.pitch - dip > -1.1f ? g.pitch - dip : g.pitch < -1.1f ? g.pitch : -1.1f;
    const float cy = cosf(g.yaw), sy = sinf(g.yaw), cp = cosf(pitch), sp = sinf(pitch);
    const V3 ahead = {sy * cp, sp, cy * cp}, back = {-ahead.x, -ahead.y, -ahead.z};
    const V3 right = {-cy, 0, sy}, left = {cy, 0, -sy}, up = {-sy * sp, cp, -cy * sp};
    V3 neck = {feet[0], feet[1] + g.eye - 12 + g.now.up, feet[2]};
    static const V3 above = {0, 1, 0};
    neck.y += reach(neck, above, 48 * g.high, 14);
    /* the shoulder with more room behind it; the usual one unless it's much worse */
    float side[2], len[2];
    for (int i = 0; i < 2; i++) {
        const V3 out = i ? left : right;
        side[i] = reach(neck, out, g.now.side * (1 - .8f * g.high), 12);
        len[i] = reach_ball(along(neck, out, side[i]), back, right, up, g.now.back);
    }
    if (len[!g.left] > len[g.left] + 60 && side[!g.left] > 20) g.left = !g.left;
    else if (g.left && len[0] > g.now.back * .9f && side[0] > 30) g.left = 0;
    static float shift;         /* where it is between the shoulders now */
    const float to = g.left ? -side[1] : side[0];
    shift = fresh ? to : fabsf(to) < fabsf(shift) && to * shift > 0 ? to : slowly(shift, to, .35f);
    const V3 shoulder = along(neck, right, shift);
    const float free = reach_ball(shoulder, back, right, up, g.now.back) / g.now.back;
    g.squeezed = free < g.squeezed ? free : slowly(g.squeezed, free, .2f);
    const float room_back = g.squeezed * g.now.back;     /* under 70: there is only a shoulder to see */
    g.high = slowly(g.high, room_back < 40 ? 1 : room_back < 80 ? (80 - room_back) / 40 : 0, .15f);
    g.ahead = ahead;
    g.at = along(shoulder, back, g.now.back * g.squeezed);
    pos[0] = g.at.x, pos[1] = g.at.y, pos[2] = g.at.z;
    const V3 to3 = along(g.at, ahead, 500);
    target[0] = to3.x, target[1] = to3.y, target[2] = to3.z;
    *fov = g.now.fov;
    *roll = 0;
    return 1;
}

int pc_third_person(void) { return camera3_active(); }

/* Aiming: our character looks where the camera does, and his weapon points as high. */
void pc_third_aim(short *head, short *pitch) {
    const float d = around(g.yaw - heading(*head)), most = TURN / 14;
    *head = (short)(int)((float)*head + (d > most ? most : d < -most ? -most : d) * (65536 / TURN));
    int p = (int)(g.pitch * (65536 / TURN));
    if (p > -500 && p < 500) p = 0;             /* level: only then can he steady himself for a better shot */
    if (p > 0x1FFF) p = 0x1FFF;
    if (p < -0x1FFF) p = -0x1FFF;
    *pitch = (short)p;
}

/* Walking while the weapon is up: slower than without, slowest to the side and back. */
int pc_third_walk(int push, short way, int hurt, float *frame, float *share, float *side, float *ahead) {
    static float at, much, speed, dx, dz;
    static uint32_t last;
    if (pc_vblank_count - last > 6) much = at = speed = 0;
    last = pc_vblank_count;
    const int walks = push >= 0x10;
    if (walks) {
        dx = sinf(heading(way)), dz = cosf(heading(way));
        speed = slowly(speed, (dz > 0 ? 1.7f + .6f * dz : 1.7f) * (hurt ? .6f : 1), .3f);
    } else {
        speed = slowly(speed, 0, .4f);
    }
    much = slowly(much, walks ? 1 : 0, .25f);
    if (!walks && much < .05f) {
        much = at = speed = 0;
        return 0;
    }
    at += (dz < -.3f ? -1 : 1) * speed / 2.8f;  /* the walk's own speed */
    if (at < 0) at += 1000;                     /* (any number of rounds) */
    *frame = at;
    *share = much;
    *side = dx * speed;
    *ahead = dz * speed;
    return 1;
}

/* A shot from his muzzle: its axes (rows of m: right, up, ahead) and its place. It flies along the middle of the picture, beginning
 * beside the muzzle, so that it hits just what the crosshair is on; with a wall in between, from the muzzle toward what is there. */
int pc_third_shot(float *muzzle, float *m) {
    const V3 from = {muzzle[0], muzzle[1], muzzle[2]};
    const float beside = (from.x - g.at.x) * g.ahead.x + (from.y - g.at.y) * g.ahead.y + (from.z - g.at.z) * g.ahead.z;
    V3 d = g.ahead, start = along(g.at, d, beside);
    const float off = dist(from, start);
    if (beside < 0 || off > 150) return 0;
    if (off > 1) {
        const V3 over = {(start.x - from.x) / off, (start.y - from.y) / off, (start.z - from.z) / off};
        if (reach(from, over, off, 2) < off) {
            const V3 goal = along(start, d, 40 + reach(along(start, d, 40), d, 6000, 0));
            const float n = dist(goal, from);
            d = (V3){(goal.x - from.x) / n, (goal.y - from.y) / n, (goal.z - from.z) / n};
            start = from;
        }
    }
    const float flat = sqrtf(d.x * d.x + d.z * d.z);
    if (flat < .01f) return 0;
    const V3 r = {d.z / flat, 0, -d.x / flat};
    const V3 u = {d.y * r.z - d.z * r.y, d.z * r.x - d.x * r.z, d.x * r.y - d.y * r.x};
    m[0] = r.x, m[1] = r.y, m[2] = r.z;
    m[4] = u.x, m[5] = u.y, m[6] = u.z;
    m[8] = d.x, m[9] = d.y, m[10] = d.z;
    muzzle[0] = start.x, muzzle[1] = start.y, muzzle[2] = start.z;
    return 1;
}
