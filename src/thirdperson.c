/* The third-person camera (offline, and in matches on our own server): behind our own character's shoulder instead of the room's fixed cameras, aiming with a crosshair.
 *
 * The game goes on picking its fixed camera, whose zone we are in (roomcams.c func_0058E7B0): that one brings the lights and the room's
 * switches. Then pc_camera_step puts its own place and direction in the camera, so everything that asks for it (walking, sounds, what
 * faces the camera, the shadows) has the new one. Close-ups, scenes, messages with a camera of their own and cameras that a script
 * holds don't come through there and stay the game's.
 */
#include "thirdperson.h"
#include "pcport.h"
#include "settings.h"
#include "lobby.h"
#include "vif1.h"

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
extern uint8_t D_006E5940[][0x44];              /* the weapons: [5] how they are held, 0xC on the shoulder */
#ifdef VERSION_F2
#define CHARACTER 0x1100
#define WEAPON 0xCB8
#else
#define CHARACTER 0x10E0
#define WEAPON 0xCA8            /* which weapon he holds */
#endif
int32_t func_001AF4D0(void);                    /* offline */
int32_t func_005494C0(const float *from, const float *to, float *hit, float *normal, int32_t mask, int32_t skip, int32_t *kind);   /* the nearest wall between two points (collision.c) */

/* How it stands: to the side of the neck, above it, behind it, and the lens (degrees, up and down). */
typedef struct { float side, up, back, fov; } Stand;
static const Stand g_walking = {42, 14, 200, 52}, g_aiming = {44, 14, 105, 42},
                   g_launcher = {62, 30, 175, 44};     /* a tube on his shoulder would fill the picture */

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
    V3 at, ahead, neck;         /* this step's camera, and what it's turned about */
    float lift;                 /* the player's own height for it, slowly */
} camera3_state;
#define g camera3_state

/* Online on our own server too (the user's word of 2026-12-30: it is his own camera, and Obsrv allows it as well). */
int camera3_can(void) { return !settings.original && (func_001AF4D0() || lobby_in_match()); }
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

/* --- The options window's page shows what it changes: the game stands still then (playing.c), and only the camera goes on. */
static uint32_t g_asked;                        /* the last v-blank at which the game could have done that */
static int g_preview, g_preview_aim;
int pc_camera_preview(void) {
    g_asked = pc_vblank_count ? pc_vblank_count : 1;
    return g_preview && camera3_active();
}
int camera3_can_preview(void) { return camera3_active() && camera3_can() && func_001AF4D0() && g_asked && pc_vblank_count - g_asked < 6 && !D_0048BF60[0xC4] && !game__D_00720BE0[4]; }
void camera3_preview(int on, int aim) { g_preview = on, g_preview_aim = on && aim; }

static const uint8_t *me(void) { return D_00476DD0 + (D_0048BF60[0x1D] & 3) * CHARACTER; }
/* The weapon is up or coming up (action 2, its kinds that aim, fire or bring it up again). */
static int aims(void) {
    const uint8_t *act = me() + 8;
    if (g_preview) return g_preview_aim;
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
    const float k = .0022f * (float)settings.camera_mouse / 100 * (g.now.fov / (float)settings.camera_lens);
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
    const float speed = 3.1f * dt * (float)settings.camera_stick / 100 * (g.now.fov / (float)settings.camera_lens);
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

/* --- What was drawn (vu1.cpp) ------------------------------------------------------------------------
 *
 * The walls above leave out much that hides him: crates, shelves, lamps. From nine places on his body to where the camera would be: when
 * half of them are hidden by something that is drawn, the camera comes nearer, to before it. One of them hidden is a pole or a cable. */
static const float *g_solids;
static uint32_t g_solid_count;

/* The part of the way (0-1) from a to b at which the first triangle is; 1: free. */
static float clear_to(V3 a, V3 b) {
    const V3 d = {b.x - a.x, b.y - a.y, b.z - a.z};
    float best = 1;
    const float *t = g_solids;
    for (uint32_t i = 0; i < g_solid_count; i++, t += 9) {
        const V3 e = {t[3] - t[0], t[4] - t[1], t[5] - t[2]}, f = {t[6] - t[0], t[7] - t[1], t[8] - t[2]};
        const V3 p = {d.y * f.z - d.z * f.y, d.z * f.x - d.x * f.z, d.x * f.y - d.y * f.x};
        const float det = e.x * p.x + e.y * p.y + e.z * p.z;
        if (fabsf(det) < 1e-3f) continue;
        const float k = 1 / det;
        const V3 s = {a.x - t[0], a.y - t[1], a.z - t[2]};
        const float u = (s.x * p.x + s.y * p.y + s.z * p.z) * k;
        if (u < 0 || u > 1) continue;
        const V3 q = {s.y * e.z - s.z * e.y, s.z * e.x - s.x * e.z, s.x * e.y - s.y * e.x};
        const float v = (d.x * q.x + d.y * q.y + d.z * q.z) * k;
        if (v < 0 || u + v > 1) continue;
        const float at = (f.x * q.x + f.y * q.y + f.z * q.z) * k;
        if (at > .02f && at < best) best = at;
    }
    return best;
}
/* How much of the way back (0-1) from the shoulder he is still seen from. */
static float seen_from(V3 body, V3 shoulder, V3 right, V3 back, float len) {
    static const float spots[9][2] = {{0, 6}, {-12, -18}, {12, -18}, {0, -34}, {-13, -50}, {13, -50}, {0, -66}, {-8, -88}, {8, -88}};
    if (!g_solid_count || len < 10) return 1;
    const V3 eye = along(shoulder, back, len);
    const float low = g.eye > 100 ? 1 : g.eye < 30 ? .3f : g.eye / 100;      /* (crawling, his knees aren't under the floor) */
    float t[9];
    for (int i = 0; i < 9; i++) {
        const V3 from = {body.x + right.x * spots[i][0], body.y + spots[i][1] * low, body.z + right.z * spots[i][0]};
        float v = clear_to(from, eye);
        int k = i;
        for (; k && t[k - 1] > v; k--) t[k] = t[k - 1];
        t[k] = v;
    }
    if (t[4] >= 1) return 1;                    /* (most of him) */
    const float at = t[4] * len - 12;
    return at < 0 ? 0 : at / len;
}

/* How many of eight lines from the camera into the picture, four to each side (6 to 25 degrees), end at something nearer than he is:
 * a door's frame or a cupboard's side right beside the lens fills a third of the picture. */
static int beside(V3 eye, V3 ahead, V3 right, float len, float lens) {
    static const float slant[4] = {.12f, .22f, .32f, .43f};
    int n = 0;
    for (int i = 0; i < 8; i++) {
        const float k = (i & 1 ? slant[i / 2] : -slant[i / 2]) * lens / 52, one = 1 / sqrtf(1 + k * k), far = len * .8f;
        const V3 d = {(ahead.x + right.x * k) * one, ahead.y * one, (ahead.z + right.z * k) * one};
        n += reach(eye, d, far, 0) < far || clear_to(eye, along(eye, d, far)) < 1;
    }
    return n;
}

static float slowly(float a, float b, float k) { return a + (b - a) * k; }

/* How it is to stand now, by the player's own choices (options.cpp, page "Camera"). */
static Stand wanted(const uint8_t *o) {
    Stand s = g_walking;
    const int aim = aims();
    if (aim) {
        const Stand *const a = D_006E5940[*(const uint16_t *)(o + WEAPON)][5] == 0xC ? &g_launcher : &g_aiming;
        const float zoom = (float)settings.camera_zoom / 100;
        s = (Stand){a->side, a->up, slowly(g_walking.back, a->back, zoom), slowly(g_walking.fov, a->fov, zoom)};
    }
    const float side = s.side * (float)settings.camera_side / 100;
    s.side = aim && side < 26 ? 26 : side;      /* (he mustn't stand before the crosshair) */
    s.back *= (float)settings.camera_back / 100;
    if (s.back < 55) s.back = 55;
    s.fov *= (float)settings.camera_lens / g_walking.fov;
    return s;
}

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
        g.now = wanted(o);
        g.lift = (float)settings.camera_height;
        g.steps = 0;
        g.eye = up_now;
        g.squeezed = 1;
        g.left = settings.camera_left;
        g.high = 0;
    }
    g.room = room;
    g.steps++;
    g.turned = fabsf(around(g.yaw - g.last_yaw)) + fabsf(g.pitch - g.last_pitch);
    g.last_yaw = g.yaw, g.last_pitch = g.pitch;
    g.last = pc_vblank_count ? pc_vblank_count : 1;
    const Stand want = wanted(o);
    g.now.side = slowly(g.now.side, want.side, .3f);
    g.now.up = slowly(g.now.up, want.up, .3f);
    g.now.back = slowly(g.now.back, want.back, .3f);
    g.now.fov = slowly(g.now.fov, want.fov, .3f);
    g.lift = slowly(g.lift, (float)settings.camera_height, .3f);
    g.eye = slowly(g.eye, up_now, .2f);

    const float dip = aims() ? 0 : .55f * g.high, pitch = g.pitch - dip > -1.1f ? g.pitch - dip : g.pitch < -1.1f ? g.pitch : -1.1f;
    const float cy = cosf(g.yaw), sy = sinf(g.yaw), cp = cosf(pitch), sp = sinf(pitch);
    const V3 ahead = {sy * cp, sp, cy * cp}, back = {-ahead.x, -ahead.y, -ahead.z};
    const V3 right = {-cy, 0, sy}, left = {cy, 0, -sy}, up = {-sy * sp, cp, -cy * sp};
    V3 neck = {feet[0], feet[1] + g.eye - 12 + g.now.up, feet[2]};
    static const V3 above = {0, 1, 0};
    /* He crawls (no health left, or a low passage): from above him, as far as the ceiling allows. At his ears' height his own body would fill the picture. */
    const float lift = g.lift + (g.eye < 80 ? (80 - g.eye) * 1.6f : 0);
    if (lift > 0) {
        neck.y += reach(neck, above, lift, 14);
    } else {                    /* (not into the floor when he crouches) */
        const float least = feet[1] + (g.eye < 60 ? g.eye * .5f : 30);
        neck.y = neck.y + lift > least ? neck.y + lift : neck.y < least ? neck.y : least;
    }
    neck.y += reach(neck, above, 48 * g.high, 14);
    /* the shoulder with more room behind it; the usual one (which the player chose) unless it's much worse */
    const int usual = settings.camera_left;
    float side[2], len[2];
    for (int i = 0; i < 2; i++) {
        const V3 out = i ? left : right;
        side[i] = reach(neck, out, g.now.side * (1 - .8f * g.high), 12);
        len[i] = reach_ball(along(neck, out, side[i]), back, right, up, g.now.back);
    }
    if (len[!g.left] > len[g.left] + 60 && side[!g.left] > g.now.side * .5f) g.left = !g.left;
    else if (g.left != usual && len[usual] > g.now.back * .9f && side[usual] >= g.now.side * .7f) g.left = usual;
    static float shift;         /* where it is between the shoulders now */
    float to = g.left ? -side[1] : side[0];
    g_solids = vu1_solids(&neck.x, g.now.back + 70, &g_solid_count);
    /* Nearer to the middle, or past it, when something beside the lens would fill the picture: softly, and back when the usual place has been
       good for a while. Not while he aims: the picture stays quiet then. */
    static const float tries[5] = {1, .6f, .25f, -.3f, -.9f};
    static int pick, good;
    static float share = 1;
    if (fresh) pick = good = 0;
    if (!aims() || fresh) {
        int n[5], best = pick;
        for (int i = 0; i < 5; i++) {
            if (i && i != pick && n[0] <= 1) { n[i] = 9; continue; }
            float at = to * tries[i];
            at = at < -side[1] ? -side[1] : at > side[0] ? side[0] : at;
            const V3 from = along(neck, right, at);
            const float way = reach_ball(from, back, right, up, g.now.back);
            n[i] = way < 45 ? 8 : beside(along(from, back, way), ahead, right, way, g.now.fov);
        }
        good = n[0] <= 1 ? good + 1 : 0;
        for (int i = 0; i < 5; i++) if (n[i] + (fresh ? 0 : 1) < n[best]) best = i;
        pick = good > 8 ? 0 : best;
    }
    share = fresh ? tries[pick] : slowly(share, tries[pick], .15f);
    to *= share;
    to = to < -side[1] ? -side[1] : to > side[0] ? side[0] : to;
    shift = fresh ? to : fabsf(to) < fabsf(shift) && to * shift > 0 ? to : slowly(shift, to, .35f);
    const V3 shoulder = along(neck, right, shift);
    float free = reach_ball(shoulder, back, right, up, g.now.back) / g.now.back;
    free *= seen_from((V3){feet[0], feet[1] + g.eye, feet[2]}, shoulder, right, back, free * g.now.back);
    g.squeezed = free < g.squeezed ? free : slowly(g.squeezed, free, .2f);
    const float room_back = g.squeezed * g.now.back;     /* under 70: there is only a shoulder to see */
    const float little = g.now.back * .76f < 80 ? g.now.back * .76f : 80;       /* (a camera that is to be near isn't one without room) */
    g.high = slowly(g.high, room_back < little / 2 ? 1 : room_back < little ? (little - room_back) / (little / 2) : 0, .15f);
    g.ahead = ahead;
    g.neck = neck;
    g.at = along(shoulder, back, g.now.back * g.squeezed);
    pos[0] = g.at.x, pos[1] = g.at.y, pos[2] = g.at.z;
    const V3 to3 = along(g.at, ahead, 500);
    target[0] = to3.x, target[1] = to3.y, target[2] = to3.z;
    *fov = g.now.fov;
    *roll = 0;
    return 1;
}

int pc_third_person(void) { return camera3_active(); }

/* With the mouse a shot hits what the crosshair is on and nothing beside it; with a stick the original's help stays (hits.c). */
static int g_by_pad;
void camera3_by_pad(int pad) { g_by_pad = pad; }
int pc_exact_shots(void) { return camera3_active() && !g_by_pad; }

/* --- Seen through ----------------------------------------------------------------------------------------
 *
 * Whoever stands right before the camera, or between it and our player, is drawn see-through; enemies less than friends, since one
 * has to see them. Our player too, when there is so little room that the camera is at his neck. Slowly in and out. */
#define BODY 165                /* how high they are */
static float blocks(const float *feet) {        /* 0-1: how much someone who stands there is in the way */
    const V3 neck = g.neck, d = {neck.x - g.at.x, neck.y - g.at.y, neck.z - g.at.z};
    float most = 0;
    for (int i = 0; i <= 8; i++) {              /* along the first four fifths of the way to him */
        const V3 p = along(g.at, d, .1f * (float)i);
        if (p.y < feet[1] - 20 || p.y > feet[1] + BODY + 20) continue;
        const float x = feet[0] - p.x, z = feet[2] - p.z, off = sqrtf(x * x + z * z);
        const float in = (i ? 70 : 130) - off;  /* a body is about 30 thick; at the camera more, as the picture opens there */
        if (i == 0 && off > 40 && x * g.ahead.x + z * g.ahead.z < 0) continue;  /* (behind it) */
        if (in > most * 30) most = in > 30 ? 1 : in / 30;
    }
    return most;
}
unsigned int pc_seen_color(const float *feet, int type, const void *who, unsigned int color, int layers) {
    static struct { const void *who; uint32_t last; float seen; } known[24];
    if (!camera3_active()) return color;
    int k = 0;
    for (int i = 0; i < 24; i++) {
        if (known[i].who == who) { k = i; break; }
        if (known[i].last < known[k].last) k = i;
    }
    const uint32_t since = pc_vblank_count - known[k].last;
    if (known[k].who != who || since) {         /* (asked several times a step) */
        float want;
        if (who == (const void *)me()) {
            const float x = g.at.x - feet[0], z = g.at.z - feet[2], off = sqrtf(x * x + z * z);
            want = off > 60 ? 1 : off < 35 ? .3f : .3f + .7f * (off - 35) / 25;
        } else {
            want = 1 - blocks(feet) * (type == 2 ? .6f : .85f);
        }
        if (known[k].who != who || since > 20) known[k].seen = want;
        known[k].who = who;
        known[k].last = pc_vblank_count;
        const float step = .09f * (float)(since > 4 ? 4 : since);
        const float to = want - known[k].seen;
        known[k].seen += to > step ? step : to < -step ? -step : to;
    }
    if (known[k].seen > .99f) return color;
    const float seen = known[k].seen;
    return (color & 0xFFFFFF) | (unsigned int)((float)(color >> 24) * (layers ? seen * seen : seen)) << 24;
}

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
int pc_third_walk(int push, short way, int hurt, float *frame, float *share, float *side, float *ahead, float *legs) {
    static float at, much, speed, dx, dz, hips;
    static int back;
    static uint32_t last;
    if (pc_vblank_count - last > 6) much = at = speed = hips = 0;
    last = pc_vblank_count;
    const int walks = push >= 0x10;
    if (walks) {                /* his legs turn to where he goes, up to 70 degrees; to the back they walk backwards */
        const float to = heading(way), most = 1.22f;
        dx = sinf(to), dz = cosf(to);
        back = dz < (back ? .1f : -.25f);
        const float turned = around(back ? to + TURN / 2 : to), want = turned > most ? most : turned < -most ? -most : turned;
        hips = slowly(hips, want, .3f);
        speed = slowly(speed, (dz > 0 ? 1.8f + .5f * dz : 1.8f) * (hurt ? .6f : 1), .3f);
    } else {
        speed = slowly(speed, 0, .4f);
    }
    much = slowly(much, walks ? 1 : 0, .25f);
    if (!walks && much < .05f) {
        much = at = speed = 0;
        return 0;
    }
    at += (back ? -1 : 1) * speed / 1.58f;      /* what the walk does in a frame of its motion */
    if (at < 0) at += 1000;                     /* (any number of rounds) */
    *frame = at;
    *share = much;
    *side = dx * speed;
    *ahead = dz * speed;
    *legs = hips;
    return 1;
}

/* A shot from his muzzle: its axes (rows of m: right, up, ahead) and its place. It flies along the middle of the picture, beginning
 * beside the muzzle, so that it hits just what the crosshair is on; with a wall in between, from the muzzle toward what is there. */
int pc_third_shot(float *muzzle, float *m) {
    const V3 from = {muzzle[0], muzzle[1], muzzle[2]};
    const float beside = (from.x - g.at.x) * g.ahead.x + (from.y - g.at.y) * g.ahead.y + (from.z - g.at.z) * g.ahead.z;
    V3 d = g.ahead, start = along(g.at, d, beside);
    const float off = dist(from, start);
    if (beside < 0 || off > 250) return 0;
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
