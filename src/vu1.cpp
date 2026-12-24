// The game's VU1 programs, written natively.
//
// The game uploads small programs for VU1 and streams batches of vertices to it; each program turns
// them into a GIF packet of a triangle strip. The upload's hash only tells which one is meant: the
// work is done here. A batch starts with a quadword {kind, size}, then a GIF tag:
//   kind 1 (and 2 in the skinned programs): vertices;
//   anything else: a packet of GS registers (textures, blending) to pass on as it is, followed in
//   some programs by the material's colours.
// Strips go on from one batch to the next: every batch's packet repeats the last two vertices of
// the one before. In a vertex's position, w = 0x8000 means "don't draw the triangle ending here".
extern "C" int pc_skip_draw;     // remote.c
#include "vif1.h"
extern "C" {
#include "gs.h"
#include "log.h"
}

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {

struct Vec4 {
    float x, y, z, w;
};

inline Vec4 operator+(const Vec4 &a, const Vec4 &b) { return {a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w}; }
inline Vec4 operator-(const Vec4 &a, const Vec4 &b) { return {a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w}; }
inline Vec4 operator*(const Vec4 &a, const Vec4 &b) { return {a.x * b.x, a.y * b.y, a.z * b.z, a.w * b.w}; }
inline Vec4 operator*(const Vec4 &a, float s) { return {a.x * s, a.y * s, a.z * s, a.w * s}; }
inline float dot3(const Vec4 &a, const Vec4 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline float lower(float a, float b) { return a < b ? a : b; }
inline float higher(float a, float b) { return a > b ? a : b; }
inline Vec4 lower(const Vec4 &a, float s) { return {lower(a.x, s), lower(a.y, s), lower(a.z, s), lower(a.w, s)}; }

// A matrix as the programs keep it: four columns.
struct Mat4 {
    Vec4 c[4];
};
inline Vec4 point(const Mat4 &m, const Vec4 &v) { return m.c[0] * v.x + m.c[1] * v.y + m.c[2] * v.z + m.c[3]; }
inline Vec4 vector(const Mat4 &m, const Vec4 &v) { return m.c[0] * v.x + m.c[1] * v.y + m.c[2] * v.z; }
inline Vec4 full(const Mat4 &m, const Vec4 &v) {
    return m.c[0] * v.x + m.c[1] * v.y + m.c[2] * v.z + m.c[3] * v.w;
}

// The VU has no infinities: a division by zero gives the largest number.
constexpr float BIG = 3.4028234e38f;
inline float recip(float w) { return w != 0.0f ? 1.0f / w : BIG; }
inline float recip_sqrt(float d) { return d != 0.0f ? 1.0f / std::sqrt(std::fabs(d)) : BIG; }

inline int32_t to_int(float f) {
    if (f >= 2147483648.0f) return INT32_MAX;
    if (f > -2147483648.0f) return static_cast<int32_t>(f);
    return INT32_MIN;
}

inline const VuQword &mem(uint32_t a) { return vu1_mem[a & 1023]; }
inline Vec4 vec(uint32_t a) {
    const VuQword &q = mem(a);
    return {q.f[0], q.f[1], q.f[2], q.f[3]};
}
inline Mat4 mat(uint32_t a) { return {{vec(a), vec(a + 1), vec(a + 2), vec(a + 3)}}; }

constexpr uint32_t NO_DRAW = 0x8000;

// A vertex of a packet: ST(Q), RGBA, XYZ(F).
struct Vertex {
    float s, t, q, pad;
    int32_t rgba[4];
    int32_t x, y, z;
    uint32_t w;                         // fog in bits 4-11, NO_DRAW
};
static_assert(sizeof(Vertex) == 48, "three quadwords");

struct Packet {
    uint32_t tag[4];
    Vertex v[256 + 2];
};

// What stays from batch to batch: the last two vertices, and for clipping the last three.
Packet packet;
Vertex last[2];                         // older, newer
struct ClipVertex {
    Vec4 pos, colour, uv;
};
ClipVertex recent[3];                   // oldest first
uint32_t outside;                       // clip flags of the last three, newest in bits 0-5
Vec4 screen[3];                         // oldest first (back faces)

inline void clip_test(const Vec4 &p) {
    float w = std::fabs(p.w);
    uint32_t f = (p.x > w ? 1u : 0) | (p.x < -w ? 2u : 0) | (p.y > w ? 4u : 0) | (p.y < -w ? 8u : 0) |
                 (p.z > w ? 16u : 0) | (p.z < -w ? 32u : 0);
    outside = (outside << 6 | f) & 0x3FFFF;
}
// All three on the wrong side of the same plane.
inline bool all_outside() { return (outside & outside >> 6 & outside >> 12 & 63) != 0; }

inline void set_uv(Vertex &v, const Vec4 &uv, float q) { v.s = uv.x * q; v.t = uv.y * q; v.q = uv.z * q; v.pad = 0; }
inline void set_colour(Vertex &v, const Vec4 &c) {
    v.rgba[0] = to_int(c.x);
    v.rgba[1] = to_int(c.y);
    v.rgba[2] = to_int(c.z);
    v.rgba[3] = to_int(c.w);
}
inline void set_pos(Vertex &v, const Vec4 &p) {
    v.x = to_int(p.x * 16.0f);
    v.y = to_int(p.y * 16.0f);
    v.z = to_int(p.z * 16.0f);
}

// Texture coordinates through the texture matrix (two columns and an offset); z (1) stays.
struct UvMat {
    Vec4 u, v, o;
    Vec4 operator()(const Vec4 &t) const { return {u.x * t.x + v.x * t.y + o.x, u.y * t.x + v.y * t.y + o.y, t.z, t.w}; }
};
inline UvMat uvmat(uint32_t a) { return {vec(a), vec(a + 1), vec(a + 2)}; }

// Fog as the GS takes it in XYZF2: range.x is where it's complete, range.y the slope.
inline uint32_t fog(const Vec4 &range, float w) {
    return static_cast<uint32_t>(to_int(higher(lower((range.x - w) * range.y * 255.0f, 255.0f), 0.0f) * 16.0f)) & 0xFFFF;
}

// --- Batches -------------------------------------------------------------------------------------

struct Batch {
    uint32_t kind, at, count;           // at: the first quadword after the tag
    const uint32_t *tag;
};

Batch batch(uint32_t top) {
    const VuQword &t = mem(top + 1);
    return {mem(top).u[0] & 0xFFFF, top + 2, t.u[0] & 0x7FFF, t.u};
}

// Registers: on to the GS as they are.
void pass(const Batch &b) {
    static VuQword out[1025];
    uint32_t n = b.count < 1024 ? b.count : 1024;
    memcpy(&out[0], b.tag, 16);
    for (uint32_t i = 0; i < n; i++) out[i + 1] = mem(b.at + i);
    gs_gif_write(out, n + 1);
}

// A strip: vertex(address, out) makes one vertex; the packet starts with the last two before.
template <class F> void strip(const Batch &b, uint32_t stride, F vertex) {
    uint32_t n = b.count < 256 ? b.count : 256;
    if (n == 0) return;
    memcpy(packet.tag, b.tag, 16);
    packet.tag[0] = (packet.tag[0] & 0xFFFF8000u) | (n + 2);
    packet.v[0] = last[0];
    packet.v[1] = last[1];
    for (uint32_t i = 0; i < n; i++) vertex(b.at + i * stride, packet.v[i + 2]);
    last[0] = packet.v[n];
    last[1] = packet.v[n + 1];
    gs_gif_write(&packet, 1 + (n + 2) * 3);
}

// --- Clipping (rooms) ----------------------------------------------------------------------------

struct ClipOut {
    Mat4 to_screen;                     // from clip space
    bool fog;
    Vec4 range;
};

constexpr uint32_t CLIP_TAG = 934;      // the fan's GIF tag, uploaded with the program

// The last three vertices' triangle, cut by the view volume, as a fan.
void clip_triangle(const ClipOut &o) {
    static const struct { int axis; float side; } planes[6] = {{2, -1}, {2, 1}, {0, -1}, {0, 1}, {1, -1}, {1, 1}};
    ClipVertex buf[2][16];
    ClipVertex *in = buf[0], *out = buf[1];
    uint32_t n = 3;
    memcpy(in, recent, sizeof(recent));
    for (const auto &pl : planes) {
        uint32_t m = 0;
        auto dist = [&](const ClipVertex &v) { return (&v.pos.x)[pl.axis] - pl.side * v.pos.w; };
        auto beyond = [&](const ClipVertex &v) {
            float w = std::fabs(v.pos.w), c = (&v.pos.x)[pl.axis];
            return pl.side > 0 ? c > w : c < -w;
        };
        for (uint32_t i = 0; i < n; i++) {
            const ClipVertex &a = in[i], &b = in[i + 1 < n ? i + 1 : 0];
            bool ao = beyond(a), bo = beyond(b);
            if (!ao) out[m++] = a;
            if (ao != bo) {
                float da = dist(a), t = std::fabs(da * recip(dist(b) - da));
                out[m++] = {a.pos + (b.pos - a.pos) * t, a.colour + (b.colour - a.colour) * t, a.uv + (b.uv - a.uv) * t};
            }
        }
        if (m == 0) return;
        n = m;
        ClipVertex *s = in;
        in = out;
        out = s;
    }
    struct { uint32_t tag[4]; Vertex v[16]; } fan;
    memcpy(fan.tag, mem(CLIP_TAG).u, 16);
    fan.tag[0] += n;
    for (uint32_t i = 0; i < n; i++) {
        Vec4 p = full(o.to_screen, in[i].pos);
        float q = recip(p.w);
        Vertex &v = fan.v[i];
        set_uv(v, in[i].uv, q);
        Vec4 c = lower(in[i].colour, 128.0f);
        c.w = in[i].colour.w;
        set_colour(v, c);
        set_pos(v, p * q);
        v.w = o.fog ? fog(o.range, p.w) : 16;
    }
    gs_gif_write(&fan, 1 + n * 3);
}

// A room vertex's last steps: its place in clip space decides whether its triangle is drawn as it
// is, cut (then drawn here) or left out.
inline void finish_room(Vertex &v, uint32_t adc, const Vec4 &clip, const Vec4 &uv, const ClipOut &o) {
    recent[0] = recent[1];
    recent[1] = recent[2];
    recent[2] = {clip, {float(v.rgba[0]), float(v.rgba[1]), float(v.rgba[2]), float(v.rgba[3])}, uv};
    clip_test(clip);
    if (adc == 0 && outside != 0) {
        if (!all_outside()) clip_triangle(o);
        adc = NO_DRAW;
    }
    v.w = adc;
}

// --- The programs --------------------------------------------------------------------------------
// Each has a start (reads the constants the game put at address 0 on) and a batch part.

// Rooms lit by a point light. With fog: 0x18, without: 0x19 (its constants sit one lower).
template <bool FOG> struct LitRoom {
    Mat4 view, clip;
    UvMat uv;
    ClipOut cut;
    Vec4 range, light, diffuse, ambient;
    float reach;

    void start() {
        uint32_t k = FOG ? 1 : 0;
        range = vec(2);
        view = mat(2 + k);
        clip = mat(6 + k);
        cut = {mat(10 + k), FOG, range};
        uv = uvmat(14 + k);
        light = {vec(17 + k).x, vec(18 + k).x, vec(19 + k).x, 0};
        reach = vec(20 + k).x;
        diffuse = lower(vec(21 + k) * 128.0f, 128.0f);
        ambient = vec(22 + k);
    }
    void run(const Batch &b) {
        if (b.kind != 1) return pass(b);
        Vec4 base = vec(0), scale = vec(1);
        strip(b, 4, [&](uint32_t a, Vertex &v) {
            Vec4 pos = vec(a), normal = vec(a + 1), colour = vec(a + 2), t = uv(vec(a + 3));
            Vec4 p = point(view, pos);
            float q = recip(p.w);
            Vec4 to = light - pos;
            float d = recip_sqrt(dot3(to, to));
            float facing = higher(dot3(to * d, normal), 0.0f), near = lower(reach * d, 1.0f);
            Vec4 c = (diffuse * facing + ambient * colour) * near + base * colour;
            c.w = colour.w;
            set_uv(v, t, q);
            set_colour(v, lower(c, 128.0f) * scale);
            set_pos(v, p * q);
            finish_room(v, mem(a).u[3] & 0xFFFF, point(clip, pos), t, cut);
            if (FOG) v.w += fog(range, p.w);
        });
    }
};

// Rooms with only the vertices' own colours. With fog: 0x0E, without: 0x1A.
template <bool FOG> struct PlainRoom {
    Mat4 view, clip;
    UvMat uv;
    ClipOut cut;
    Vec4 scale, range;

    void start() {
        scale = vec(1);
        view = mat(2);
        clip = mat(6);
        uv = uvmat(10);
        range = vec(13);                // (without fog really the next matrix's first column)
        cut = {mat(FOG ? 14 : 13), FOG, range};
    }
    void run(const Batch &b) {
        if (b.kind != 1) return pass(b);
        strip(b, 3, [&](uint32_t a, Vertex &v) {
            Vec4 pos = vec(a), t = uv(vec(a + 2));
            Vec4 p = point(view, pos);
            float q = recip(p.w);
            set_uv(v, t, q);
            set_colour(v, vec(a + 1) * scale);
            set_pos(v, p * q);
            finish_room(v, mem(a).u[3] & 0xFFFF, point(clip, pos), t, cut);
            v.w += fog(range, p.w);
        });
    }
};

// Room parts with their own colours that aren't cut: a triangle that reaches outside goes. With fog: 0x0D, without: 0x0A.
template <bool FOG> struct Plain {
    Mat4 view, clip;
    UvMat uv;
    Vec4 scale, range;

    void start() {
        scale = vec(1);
        view = mat(2);
        clip = mat(6);
        uv = uvmat(10);
        if (FOG) range = vec(13);
    }
    void run(const Batch &b) {
        if (b.kind != 1) return pass(b);
        strip(b, 3, [&](uint32_t a, Vertex &v) {
            Vec4 pos = vec(a), p = point(view, pos);
            float q = recip(p.w);
            set_uv(v, uv(vec(a + 2)), q);
            set_colour(v, vec(a + 1) * scale);
            set_pos(v, p * q);
            clip_test(point(clip, pos));
            v.w = outside != 0 ? NO_DRAW : mem(a).u[3] & 0xFFFF;
            if (FOG) v.w += fog(range, p.w);
        });
    }
};

// The same without a texture matrix or fog: 0x05.
struct PlainUv {
    Mat4 view, clip;
    Vec4 scale;

    void start() {
        scale = vec(1);
        view = mat(2);
        clip = mat(6);
    }
    void run(const Batch &b) {
        if (b.kind != 1) return pass(b);
        strip(b, 3, [&](uint32_t a, Vertex &v) {
            Vec4 pos = vec(a), p = point(view, pos);
            float q = recip(p.w);
            set_uv(v, vec(a + 2), q);
            set_colour(v, vec(a + 1) * scale);
            set_pos(v, p * q);
            clip_test(point(clip, pos));
            v.w = outside != 0 ? NO_DRAW : mem(a).u[3] & 0xFFFF;
        });
    }
};

// And without a texture: 0x06. Its vertices are only a colour and a place.
struct Coloured {
    struct Short {
        int32_t rgba[4];
        int32_t x, y, z;
        uint32_t w;
    };
    struct {
        uint32_t tag[4];
        Short v[256 + 2];
    } out;
    Short before[2];
    Mat4 view, clip;
    Vec4 scale;

    void start() {
        scale = vec(1);
        view = mat(2);
        clip = mat(6);
    }
    void run(const Batch &b) {
        if (b.kind != 1) return pass(b);
        uint32_t n = b.count < 256 ? b.count : 256;
        if (n == 0) return;
        memcpy(out.tag, b.tag, 16);
        out.tag[0] = (out.tag[0] & 0xFFFF8000u) | (n + 2);
        out.v[0] = before[0];
        out.v[1] = before[1];
        for (uint32_t i = 0; i < n; i++) {
            uint32_t a = b.at + i * 2;
            Vertex v;
            Vec4 pos = vec(a), p = point(view, pos);
            set_colour(v, vec(a + 1) * scale);
            set_pos(v, p * recip(p.w));
            clip_test(point(clip, pos));
            v.w = outside != 0 ? NO_DRAW : mem(a).u[3] & 0xFFFF;
            memcpy(&out.v[i + 2], v.rgba, sizeof(Short));
        }
        before[0] = out.v[n];
        before[1] = out.v[n + 1];
        gs_gif_write(&out, 1 + (n + 2) * 2);
    }
};

// Characters: vertices moved by one bone (kind 1) or four with weights (kind 2), lit by a
// directional light and two point lights, with fog. 0x13 leaves out back faces, 0x15 doesn't; 0x10 (the things
// of cutscenes) cuts what reaches outside like the rooms' programs, and has neither texture matrix nor scale.
// RIGID: without bones, the lights and matrices in the thing's own space; 0x12 leaves out back faces, 0x14 doesn't.
template <bool CULL, bool CUT = false, bool RIGID = false> struct Skinned {
    Mat4 view, clip;
    ClipOut cut;
    Vec4 scale, range, lx, ly, lz, reach;
    Vec4 diffuse[3], ambient[3], base;
    int32_t alpha;

    void start() {
        uint32_t k = CUT ? 1 : 0;
        scale = CUT ? Vec4{1, 1, 1, 1} : vec(1);
        range = vec(2 - k);
        view = mat(3 - k);
        clip = mat(7 - k);
        if (CUT) cut = {mat(10), true, range};
        lx = vec(14);                   // x: the direction, y and z: the point lights' places
        ly = vec(15);
        lz = vec(16);
        reach = vec(17);
    }
    void material(uint32_t a) {
        Vec4 d = vec(a), m = vec(a + 1);
        for (uint32_t i = 0; i < 3; i++) {
            diffuse[i] = lower(d * vec(18 + i) * 128.0f, 128.0f);
            ambient[i] = lower(m * vec(21 + i), 128.0f);
        }
        base = lower(m * vec(0), 128.0f);
        alpha = to_int(d.w * scale.w);
    }
    void run(const Batch &b) {
        if (b.kind != 1 && (RIGID || b.kind != 2)) {
            material(b.at + b.count);
            return pass(b);
        }
        UvMat uv = CUT ? UvMat{{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 0, 0}} : uvmat(11);
        bool weights = b.kind == 2;
        strip(b, RIGID ? 3 : 5, [&](uint32_t a, Vertex &v) {
            Vec4 pos = vec(a), normal = vec(a + 1);
            const VuQword &bone = mem(a + 3);
            Vec4 place, n;
            if (RIGID) {
                place = pos;
                n = normal;
            } else if (weights) {
                Vec4 w = vec(a + 4);
                Mat4 m;
                for (uint32_t c = 0; c < 4; c++)
                    m.c[c] = vec(bone.u[0] + c) * w.x + vec(bone.u[1] + c) * w.y + vec(bone.u[2] + c) * w.z +
                             vec(bone.u[3] + c) * w.w;
                place = point(m, pos);
                n = vector(m, normal);
                n = n * recip_sqrt(dot3(n, n));
            } else {
                place = point(mat(bone.u[0]), pos);
                n = vector(mat(bone.u[1]), normal);
            }
            Vec4 p = point(view, place);
            float q = recip(p.w);
            Vec4 at = p * q;

            Vec4 one = {lx.y - place.x, ly.y - place.y, lz.y - place.z, 0};
            Vec4 two = {lx.z - place.x, ly.z - place.y, lz.z - place.z, 0};
            float d1 = recip_sqrt(dot3(one, one)), d2 = recip_sqrt(dot3(two, two));
            float near1 = lower(reach.y * d1, 1.0f), near2 = lower(reach.z * d2, 1.0f);
            float f0 = higher(lx.x * n.x + ly.x * n.y + lz.x * n.z, 0.0f);
            float f1 = higher(dot3(one, n) * d1, 0.0f) * near1, f2 = higher(dot3(two, n) * d2, 0.0f) * near2;
            Vec4 c = diffuse[0] * f0 + diffuse[1] * f1 + diffuse[2] * f2 + ambient[0] + ambient[1] * near1 +
                     ambient[2] * near2 + base;

            Vec4 t = uv(vec(a + 2));
            set_uv(v, t, q);
            set_colour(v, lower(c, 128.0f) * scale);
            v.rgba[3] = alpha;
            set_pos(v, at);
            if (CUT) {
                finish_room(v, mem(a).u[3] & 0xFFFF, point(clip, place), t, cut);
                v.w += fog(range, p.w);
                return;
            }
            clip_test(point(clip, place));
            screen[0] = screen[1];
            screen[1] = screen[2];
            screen[2] = at;
            uint32_t adc = mem(a).u[3] & 0xFFFF;
            if (outside != 0) adc = NO_DRAW;
            else if (CULL && adc == 0) {
                Vec4 e = screen[1] - screen[0], f = screen[2] - screen[0];
                if ((f.x * e.y - e.x * f.y) * normal.w < 0.0f) adc = NO_DRAW;
            }
            v.w = adc + fog(range, p.w);
        });
    }
};

using SkinnedCut = Skinned<false, true>;
template <bool CULL> using Rigid = Skinned<CULL, false, true>;

// Effects lit by three directional lights (they have a normal where the unlit ones have none), without fog. 0x07.
struct LitEffect {
    Mat4 view, clip;
    UvMat uv;
    Vec4 lx, ly, lz;                    // the three directions' x, y and z
    Vec4 light[3], everywhere;
    Vec4 diffuse[3], base;
    int32_t alpha;

    void start() {
        view = mat(1);
        clip = mat(5);
        lx = vec(9);
        ly = vec(10);
        lz = vec(11);
        for (uint32_t i = 0; i < 3; i++) light[i] = vec(12 + i);
        everywhere = vec(15) + vec(0);
        uv = uvmat(16);
    }
    void run(const Batch &b) {
        if (b.kind != 1) {
            Vec4 d = vec(b.at + b.count);
            for (uint32_t i = 0; i < 3; i++) diffuse[i] = lower(d * light[i] * 128.0f, 128.0f);
            base = lower(everywhere * vec(b.at + b.count + 1), 128.0f);
            alpha = to_int(d.w);
            return pass(b);
        }
        strip(b, 3, [&](uint32_t a, Vertex &v) {
            Vec4 pos = vec(a), n = vec(a + 1), p = point(view, pos);
            float q = recip(p.w);
            Vec4 c = base;
            for (uint32_t i = 0; i < 3; i++)
                c = c + diffuse[i] * higher((&lx.x)[i] * n.x + (&ly.x)[i] * n.y + (&lz.x)[i] * n.z, 0.0f);
            set_uv(v, uv(vec(a + 2)), q);
            set_colour(v, lower(c, 128.0f));
            v.rgba[3] = alpha;
            set_pos(v, p * q);
            clip_test(point(clip, pos));
            v.w = outside != 0 ? NO_DRAW : mem(a).u[3] & 0xFFFF;
        });
    }
};

// Shadows: a texture in one colour. 0x08.
struct Shadow {
    Mat4 view, clip;
    UvMat uv;
    Vec4 colour;

    void start() {
        view = mat(1);
        clip = mat(5);
        uv = uvmat(9);
    }
    void run(const Batch &b) {
        if (b.kind != 1) {
            Vec4 c = vec(b.at + b.count);
            colour = lower(c * 128.0f, 128.0f);
            colour.w = c.w;
            return pass(b);
        }
        strip(b, 2, [&](uint32_t a, Vertex &v) {
            Vec4 pos = vec(a), p = point(view, pos);
            float q = recip(p.w);
            set_uv(v, uv(vec(a + 1)), q);
            set_colour(v, colour);
            set_pos(v, p * q);
            clip_test(point(clip, pos));
            v.w = outside != 0 ? NO_DRAW : mem(a).u[3] & 0xFFFF;
        });
    }
};

// --- Which one -----------------------------------------------------------------------------------

template <class P> P program;
template <class P> void start_one() { program<P>.start(); }
template <class P> void run_one(uint32_t top) { program<P>.run(batch(top)); }

struct Program {
    uint64_t hash;
    int index;                          // the game's number for it (func_001983E0)
    void (*start)();
    void (*run)(uint32_t top);
    unsigned long starts, runs;
};
#define NATIVE(...) start_one<__VA_ARGS__>, run_one<__VA_ARGS__>, 0, 0
#define MISSING nullptr, nullptr, 0, 0
Program programs[] = {
    {0x0f5ad22fd497da41ull, 0x00, MISSING},
    {0xe248a5190976db0full, 0x01, MISSING},
    {0x91941cb62f856c9bull, 0x02, MISSING},
    {0x50366cda3160d0e5ull, 0x03, MISSING},
    {0x54d4c1f4091d420bull, 0x04, MISSING},
    {0x880474aee2971b4cull, 0x05, NATIVE(PlainUv)},
    {0x3d5383613421d797ull, 0x06, NATIVE(Coloured)},
    {0x49ae4ce1672c1814ull, 0x07, NATIVE(LitEffect)},
    {0x2b070b8ffa656a65ull, 0x08, NATIVE(Shadow)},
    {0x0e752793cef810c4ull, 0x09, MISSING},
    {0x78ad6a1fe1df7d23ull, 0x0A, NATIVE(Plain<false>)},
    {0xc79412887c619aadull, 0x0B, MISSING},
    {0x7ea76236b8dc7ccbull, 0x0C, MISSING},
    {0x7809f599575fe104ull, 0x0D, NATIVE(Plain<true>)},
    {0x64762fcab10967c9ull, 0x0E, NATIVE(PlainRoom<true>)},
    {0xcde2da99a3fbe587ull, 0x0F, MISSING},
    {0x650c32ec4eb0e312ull, 0x10, NATIVE(SkinnedCut)},
    {0xac1cee4083449bccull, 0x11, MISSING},
    {0xb22ae6f29256cc92ull, 0x12, NATIVE(Rigid<true>)},
    {0xb8364be8c532a495ull, 0x13, NATIVE(Skinned<true>)},
    {0x0540b155fffb678full, 0x14, NATIVE(Rigid<false>)},
    {0xd7431b51e7d3ae65ull, 0x15, NATIVE(Skinned<false>)},
    {0x0b6a56c4802a9c08ull, 0x16, MISSING},
    {0x42e9c3f760f9db8cull, 0x17, MISSING},
    {0xd6accbb7444d74edull, 0x18, NATIVE(LitRoom<true>)},
    {0x42783a7ac43b603aull, 0x19, NATIVE(LitRoom<false>)},
    {0x7a3d670ac73336fbull, 0x1A, NATIVE(PlainRoom<false>)},
};
Program *current;

}

extern "C" void vu1_program(uint64_t hash, uint32_t len) {
    current = nullptr;
    for (Program &p : programs)
        if (p.hash == hash) current = &p;
    if (!current) {
        log_warn("vu1: unknown program %016llx (%u instructions)", (unsigned long long)hash, len);
    } else if (!current->run && current->starts == 0) {
        log_warn("vu1: program %02x isn't written yet, what it draws is missing", current->index);
        current->starts = 1;
    }
}

extern "C" void vu1_run(int entry, uint32_t top, uint32_t) {
    if (!current) return;
    if (entry >= 0) {
        current->starts++;
        if (current->start) current->start();
    } else {
        current->runs++;
        if (current->run && !pc_skip_draw) current->run(top);
    }
}

extern "C" void vu1_report(void) {
    if (!getenv("OUTBREAK_TRACE_VU")) return;
    for (const Program &p : programs)
        if (p.starts) fprintf(stderr, "vu1: program %02x: %lu starts, %lu batches\n", p.index, p.starts, p.runs);
}
