// The graphics card renderer: the GS's primitives drawn with OpenGL 3.3 (and ARB_clip_control).
//
// It takes the same primitives as the software rasterizer (GsRenderer, gs_draw.h). A buffer the game
// draws into (a frame, the depth buffer, the shadows) becomes a "target": a texture on the card. GS
// memory stays the meeting place: a target knows which 8 KiB pages it covers and which of them hold
// something newer than memory (owner); those are written back when something else wants to read them,
// and a target whose pages were written to by others is loaded again before it's drawn into.
//
// The same picture as the software rasterizer's: it samples a pixel at its corner, so everything is
// moved by half a pixel here; the shader does the texture, colour and fog arithmetic in the same whole
// numbers. The card itself only interpolates and blends. It rounds where the GS cuts off, so a
// see-through pixel can be one step (of 255) away; blends the card can't do read the picture back in
// the shader and are exact.
//
// At a higher resolution (scale) each of the original's pixels is scale * scale here, the first of them
// at the original's place.
//
// Primitives are queued and handed to the driver together (submit), usually once a frame.
#include "gpu.h"
extern "C" {
#include "log.h"
}
#include "texcache.h"
#include "vif1.h"

#include <GL/glcorearb.h>       // third_party/khronos

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {

// --- OpenGL --------------------------------------------------------------------------------------

#define GL_FUNCTIONS(F) \
    F(PFNGLACTIVETEXTUREPROC, ActiveTexture) F(PFNGLATTACHSHADERPROC, AttachShader) F(PFNGLBEGINQUERYPROC, BeginQuery) \
    F(PFNGLBINDBUFFERPROC, BindBuffer) F(PFNGLBINDFRAMEBUFFERPROC, BindFramebuffer) F(PFNGLBINDSAMPLERPROC, BindSampler) \
    F(PFNGLBINDTEXTUREPROC, BindTexture) F(PFNGLBINDVERTEXARRAYPROC, BindVertexArray) \
    F(PFNGLBLENDEQUATIONSEPARATEPROC, BlendEquationSeparate) F(PFNGLBLENDFUNCSEPARATEPROC, BlendFuncSeparate) \
    F(PFNGLBUFFERDATAPROC, BufferData) F(PFNGLBUFFERSUBDATAPROC, BufferSubData) \
    F(PFNGLCHECKFRAMEBUFFERSTATUSPROC, CheckFramebufferStatus) F(PFNGLCLEARPROC, Clear) F(PFNGLCLEARCOLORPROC, ClearColor) \
    F(PFNGLCLIPCONTROLPROC, ClipControl) F(PFNGLCOLORMASKPROC, ColorMask) F(PFNGLCOMPILESHADERPROC, CompileShader) \
    F(PFNGLCOPYTEXSUBIMAGE2DPROC, CopyTexSubImage2D) F(PFNGLCREATEPROGRAMPROC, CreateProgram) \
    F(PFNGLCREATESHADERPROC, CreateShader) F(PFNGLDELETEFRAMEBUFFERSPROC, DeleteFramebuffers) \
    F(PFNGLDELETETEXTURESPROC, DeleteTextures) F(PFNGLDEPTHFUNCPROC, DepthFunc) F(PFNGLDEPTHMASKPROC, DepthMask) \
    F(PFNGLDISABLEPROC, Disable) F(PFNGLDRAWARRAYSPROC, DrawArrays) F(PFNGLDRAWBUFFERPROC, DrawBuffer) \
    F(PFNGLENABLEPROC, Enable) F(PFNGLENABLEVERTEXATTRIBARRAYPROC, EnableVertexAttribArray) F(PFNGLENDQUERYPROC, EndQuery) \
    F(PFNGLFRAMEBUFFERTEXTURE2DPROC, FramebufferTexture2D) F(PFNGLGENBUFFERSPROC, GenBuffers) \
    F(PFNGLGENFRAMEBUFFERSPROC, GenFramebuffers) F(PFNGLGENQUERIESPROC, GenQueries) F(PFNGLGENSAMPLERSPROC, GenSamplers) \
    F(PFNGLGENTEXTURESPROC, GenTextures) F(PFNGLGENVERTEXARRAYSPROC, GenVertexArrays) F(PFNGLGETERRORPROC, GetError) \
    F(PFNGLGETINTEGERVPROC, GetIntegerv) F(PFNGLGETPROGRAMINFOLOGPROC, GetProgramInfoLog) F(PFNGLGETPROGRAMIVPROC, GetProgramiv) \
    F(PFNGLGETQUERYOBJECTIVPROC, GetQueryObjectiv) F(PFNGLGETQUERYOBJECTUI64VPROC, GetQueryObjectui64v) \
    F(PFNGLGETSHADERINFOLOGPROC, GetShaderInfoLog) F(PFNGLGETSHADERIVPROC, GetShaderiv) F(PFNGLGETSTRINGPROC, GetString) \
    F(PFNGLGETSTRINGIPROC, GetStringi) F(PFNGLGETUNIFORMLOCATIONPROC, GetUniformLocation) F(PFNGLLINKPROGRAMPROC, LinkProgram) \
    F(PFNGLPIXELSTOREIPROC, PixelStorei) F(PFNGLREADPIXELSPROC, ReadPixels) F(PFNGLSAMPLERPARAMETERIPROC, SamplerParameteri) \
    F(PFNGLSCISSORPROC, Scissor) F(PFNGLSHADERSOURCEPROC, ShaderSource) F(PFNGLTEXIMAGE2DPROC, TexImage2D) \
    F(PFNGLTEXPARAMETERIPROC, TexParameteri) F(PFNGLTEXSUBIMAGE2DPROC, TexSubImage2D) F(PFNGLUNIFORM1IPROC, Uniform1i) F(PFNGLUNIFORM1FPROC, Uniform1f) \
    F(PFNGLUNIFORM4FPROC, Uniform4f) F(PFNGLUNIFORM4IVPROC, Uniform4iv) F(PFNGLUSEPROGRAMPROC, UseProgram) \
    F(PFNGLVERTEXATTRIBPOINTERPROC, VertexAttribPointer) F(PFNGLVERTEXATTRIBIPOINTERPROC, VertexAttribIPointer) \
    F(PFNGLVIEWPORTPROC, Viewport)

struct Gl {
#define F(type, name) type name;
    GL_FUNCTIONS(F)
#undef F
} gl;

// --- Shaders -------------------------------------------------------------------------------------

const char *const kDrawVs = R"(#version 330 core
layout(location = 0) in vec3 at;        // the original's pixels, and depth_of the depth
layout(location = 1) in vec4 colour;
layout(location = 2) in vec4 stqf;
layout(location = 3) in ivec4 uv_at;    // a sprite's texture place at its first pixel, and its steps (1/65536 texels)
layout(location = 4) in ivec4 first;    // that pixel, and its last one; z < 0: it isn't a sprite
layout(location = 5) in vec3 at_was;    // the first and the third a step of the game ago
layout(location = 6) in vec3 stq_was;
uniform float way;                      // 1: as it is now, less: on the way there
uniform vec4 size;                      // scale, 2 / width, 2 / height of the target, how much wider than 4:3 (1: not)
out vec4 col;
out vec4 tc;
flat out ivec4 uv;
flat out ivec4 first_last;
void main() {
    // half a pixel, for the GS's sampling at a pixel's corner; and less than its finest step (1/16) back, so
    // that a left or top edge through that corner has the pixel inside, whatever the card's own rule is
    vec3 to = mix(at_was, at, way);
    vec2 p = (to.xy * size.x + 0.5 - vec2(1.0 / 32.0, 1.0 / 128.0)) * size.yz;
    gl_Position = vec4(p.x - 1.0, 1.0 - p.y, to.z, 1.0);
    col = colour * 255.0;
    tc = vec4(mix(stq_was, stqf.xyz, way), stqf.w);
    uv = uv_at;
    first_last = first;
}
)";

const char *const kDrawFs = R"(#version 330 core
uniform ivec4 u[10];
uniform vec4 size;
uniform float middle;                   // the original's middle column
uniform usampler2D image;
uniform sampler2D picture;              // a target used as a texture
uniform sampler2D under;                // what is there already, for the blends the card can't do
uniform sampler2D low;                  // red before it was halved
in vec4 col;
in vec4 tc;
flat in ivec4 uv;
flat in ivec4 first_last;
layout(location = 0, index = 0) out vec4 o0;
layout(location = 0, index = 1) out vec4 o1;

#define TEXTURE u[0].x                  // 0 none, 1 an image, 2 a target
#define TFX u[0].z
#define TCC u[0].w
#define LINEAR u[1].x
#define FOG u[1].y
#define BLEND u[1].w
#define FEEDBACK u[5].z
#define SMOOTH u[9].w                   // a sprite of a movie or another full-colour picture (2: enlarged better)
#define HALF_RED u[9].y                 // the target holds red in halves (halve_red)

ivec4 bytes(vec4 c) { return ivec4(c * 255.0 + 0.5); }

int wrap(int mode, int c, int n, int lo, int hi) {
    if (mode == 0) return c & (n - 1);
    if (mode == 1) return clamp(c, 0, n - 1);
    if (mode == 2) return c < lo ? lo : c > hi ? hi : c;
    return (c & lo) | hi;
}
ivec2 place(ivec2 c) { return ivec2(wrap(u[2].z, c.x, u[2].x, u[3].x, u[3].y), wrap(u[2].w, c.y, u[2].y, u[3].z, u[3].w)); }

// a target's pixel as the texture unit would read it from memory
ivec4 as_texel(ivec4 c) {
    if (u[8].w == 0) return c;
    if (u[8].w == 2) {                  // 16 bits
        int a = c.a >> 7;
        c &= 0xF8;
        c.a = a != 0 ? u[8].y : (u[8].z != 0 && c.r + c.g + c.b == 0) ? 0 : u[8].x;
    } else {
        c.a = (u[8].z != 0 && c.r + c.g + c.b == 0) ? 0 : u[8].x;
    }
    return c;
}
ivec4 texel(ivec2 c) {
    c = place(c);
    if (TEXTURE == 1) return ivec4(texelFetch(image, c, 0));
    return as_texel(bytes(texelFetch(picture, min(c, textureSize(picture, 0) - 1), 0)));
}

// Catmull-Rom's weights for the four pixels round t (0-1 between the middle two)
vec4 cubic(float t) {
    return vec4(((2.0 - t) * t - 1.0) * t, (3.0 * t - 5.0) * t * t + 2.0, ((4.0 - 3.0 * t) * t + 1.0) * t, (t - 1.0) * t * t) * 0.5;
}

// an interpolated value at the pixel's corner itself (see the vertex shader)
#define EXACT(v) ((v) - dFdx(v) * (1.0 / 32.0) - dFdy(v) * (1.0 / 128.0))

ivec4 sample_texture(vec4 tc) {
    vec2 st;                            // in 1/16 texels
    // in a wide picture (GS_WIDE) flat sprites are narrower by size.w: back to where the original has this pixel
    ivec2 here = ivec2(gl_FragCoord.xy);
    ivec4 origin = first_last;
    if (origin.y >= 4096) {
        origin.y -= 4096;
        here.x = int(floor(((gl_FragCoord.x / size.x - middle) * size.w + middle) * size.x));
    }
    if (SMOOTH != 0 && origin.z >= 0 && size.x > 1.0) {
        // between the original's pixels, not steps of them
        ivec2 s = ivec2(size.x), p = max(here - origin.xy * s, ivec2(0)), f = p % s, g = s - f;
        if (SMOOTH == 2) {
            // sharper than straight lines between the pixels; kept between the nearest four, so that edges get no halo
            ivec2 last = origin.zw - origin.xy, m = p / s;
            vec4 wx = cubic(float(f.x) / size.x), wy = cubic(float(f.y) / size.x), sum = vec4(0.0), lo = vec4(255.0), hi = vec4(0.0);
            for (int j = 0; j < 4; j++) {
                for (int i = 0; i < 4; i++) {
                    vec4 c = vec4(texel((uv.xy + uv.zw * clamp(m + ivec2(i, j) - 1, ivec2(0), last)) >> 16));
                    sum += c * wx[i] * wy[j];
                    if ((i == 1 || i == 2) && (j == 1 || j == 2)) {
                        lo = min(lo, c);
                        hi = max(hi, c);
                    }
                }
            }
            vec4 room = (hi - lo) * 0.15;
            return ivec4(clamp(sum, max(lo - room, 0.0), min(hi + room, 255.0)) + 0.5);
        }
        ivec2 a = p / s, b = min(a + 1, origin.zw - origin.xy);
        a = (uv.xy + uv.zw * a) >> 16;
        b = (uv.xy + uv.zw * b) >> 16;
        return (texel(a) * (g.x * g.y) + texel(ivec2(b.x, a.y)) * (f.x * g.y) + texel(ivec2(a.x, b.y)) * (g.x * f.y) + texel(b) * (f.x * f.y) +
                s.x * s.x / 2) / (s.x * s.x);
    }
    if (origin.z >= 0) {                // sprites step in whole numbers: letters and frames are drawn to the pixel
        // (finer pixels stay between the first and the last of the original's: past those lies the texture's next letter)
        ivec2 s = ivec2(size.x), p = clamp(here - origin.xy * s, ivec2(0), (origin.zw - origin.xy) * s);
        ivec2 a = uv.xy + uv.zw * (p / s) + uv.zw * (p % s) / s;
        st = vec2(a >> 12);
        if (TEXTURE == 2) st = vec2(a) / 4096.0;
    } else {
        // the interpolation's error must not fall below a whole one
        st = tc.xy / (u[0].y != 0 || tc.z == 0.0 ? 1.0 : tc.z) + 0.02;
    }
    if (TEXTURE == 2 && size.x > 1.0) { // at a higher resolution its own pixels are the finer ones
        vec2 p = st / 16.0 - (LINEAR != 0 ? 0.5 : 0.0) + 0.001;
        vec2 whole = floor(p);
        ivec2 c = place(ivec2(whole)) * int(size.x) + ivec2((p - whole) * size.x);
        return as_texel(bytes(texelFetch(picture, min(c, textureSize(picture, 0) - 1), 0)));
    }
    ivec2 c = ivec2(floor(st));
    if (LINEAR == 0) return texel(c >> 4);
    c -= 8;                             // a texel's centre is at .5
    ivec2 f = c & 15;
    c >>= 4;
    return (texel(c) * ((16 - f.x) * (16 - f.y)) + texel(c + ivec2(1, 0)) * (f.x * (16 - f.y)) +
            texel(c + ivec2(0, 1)) * ((16 - f.x) * f.y) + texel(c + ivec2(1, 1)) * (f.x * f.y)) >> 8;
}

bool passes(int a) {
    int ref = u[5].y;
    switch (u[5].x & 7) {
    case 0: return false;
    case 1: return true;
    case 2: return a < ref;
    case 3: return a <= ref;
    case 4: return a == ref;
    case 5: return a >= ref;
    case 6: return a > ref;
    }
    return a != ref;
}

void main() {
    // Whole numbers, as the GS keeps them: rooms are drawn in several layers whose depths have to come out
    // equal, and two cards' interpolation (or one's, of another order of corners) needn't agree to the last bit.
    gl_FragDepth = floor(gl_FragCoord.z * 33554432.0 + 0.5) / 33554432.0;
    vec4 at = EXACT(tc), colour = EXACT(col);
    ivec4 c = clamp(ivec4(floor(colour + 0.5)), 0, 255);
    if (TEXTURE != 0) {
        ivec4 t = sample_texture(at);
        ivec4 r = TFX == 1 ? t : (t * c) >> 7;
        if (TFX >= 2) {
            r.rgb += c.a;
            r.a = TFX == 2 ? t.a + c.a : t.a;
        }
        if (TCC == 0) r.a = c.a;
        c = min(r, 255);
    }
    if (FOG != 0) {
        int f = clamp(int(at.w + 0.002), 0, 255);
        c.rgb = (c.rgb * f + u[4].rgb * (255 - f)) >> 8;
    }
    if (passes(c.a) == (u[5].x >= 8)) discard;      // 8: the ones that fail are wanted

    int A = u[6].x, B = u[6].y, C = u[6].z, D = u[6].w;
    if (FEEDBACK == 1) {
        ivec4 d = bytes(texelFetch(under, ivec2(gl_FragCoord.xy), 0));
        if (u[9].x == 2) d = ivec4(d.rgb & 0xF8, d.a & 0x80);
        if (u[9].x == 1) d.a = 0x80;
        int odd = HALF_RED != 0 ? int(texelFetch(low, ivec2(gl_FragCoord.xy), 0).r * 255.0 + 0.5) & 1 : 0;
        if (HALF_RED != 0) d.r = max(d.r - 128, 0) * 2 + odd;
        if (u[7].z != 0 && (d.a >> 7) != u[7].z - 1) discard;
        ivec4 r = c;
        if (BLEND != 0 && !(u[7].w != 0 && c.a < 0x80)) {
            int f = C == 0 ? c.a : C == 1 ? d.a : u[7].x;
            ivec3 va = A == 0 ? c.rgb : A == 1 ? d.rgb : ivec3(0), vb = B == 0 ? c.rgb : B == 1 ? d.rgb : ivec3(0);
            ivec3 vd = D == 0 ? c.rgb : D == 1 ? d.rgb : ivec3(0);
            r.rgb = (((va - vb) * f) >> 7) + vd;
            r.rgb = u[4].w != 0 ? clamp(r.rgb, 0, 255) : r.rgb & 255;
        }
        if (u[5].w != 0) r.a |= 0x80;
        int m = u[7].y;
        ivec4 keep = ivec4(m, m >> 8, m >> 16, m >> 24) & 255;
        r = (d & keep) | (r & ~keep);
        if (HALF_RED != 0) r.r = 128 + (r.r >> 1);
        o0 = vec4(r) / 255.0;
        o1 = vec4(0.0);
        return;
    }
    int odd = HALF_RED != 0 ? int(texelFetch(low, ivec2(gl_FragCoord.xy), 0).r * 255.0 + 0.5) & 1 : 0;
    vec3 s = vec3(c.rgb);
    float under_by = 0.0;
    if (BLEND != 0) {
        // (A - B) * C + D as source * its factor + destination * its factor
        int f = C == 0 ? c.a : u[7].x;
        int ks = int(A == 0) - int(B == 0), kd = int(A == 1) - int(B == 1);
        ivec3 own = D == 0 ? c.rgb : ivec3(0);
        under_by = abs(float(kd * f) / 128.0 + (D == 1 ? 1.0 : 0.0));
        if (kd == 0 || (f & 127) == 0) {
            ivec3 v = ((ks * c.rgb * f) >> 7) + own;
            if (HALF_RED != 0) v.r = under_by == 0.0 ? 128 + (v.r >> 1) : (v.r + odd) >> 1;
            s = vec3(abs(v));
        } else {                        // the card rounds, the GS cuts off
            s = vec3(ks * c.rgb * f) / 128.0 + vec3(own);
            if (HALF_RED != 0) s.r = (s.r + float(odd) * under_by) / 2.0 + 128.0 * (1.0 - under_by);
            s = max(abs(s) - 0.375, 0.0);
        }
    } else if (HALF_RED != 0) {
        s.r = float(128 + (c.r >> 1));
    }
    o0 = vec4(s / 255.0, float(u[5].w != 0 ? c.a | 0x80 : c.a) / 255.0);
    o1 = vec4(under_by);
    if (FEEDBACK == 2) {                // tests: what a card with exact blending would make of it
        vec3 d = texelFetch(under, ivec2(gl_FragCoord.xy), 0).rgb * 255.0;
        o0.rgb = floor(clamp(d * under_by + (BLEND != 0 && u[9].z != 0 ? -s : s), 0.0, 255.0) + 0.5) / 255.0;
        o1 = vec4(0.0);
    }
}
)";

// One triangle over the whole viewport.
const char *const kFullVs = R"(#version 330 core
out vec2 at;
void main() {
    at = vec2(gl_VertexID == 1 ? 2.0 : 0.0, gl_VertexID == 2 ? 2.0 : 0.0);
    gl_Position = vec4(at.x * 2.0 - 1.0, 1.0 - at.y * 2.0, 0.0, 1.0);
}
)";
// Between memory's size and a target's: "down" takes each original pixel's own sample.
const char *const kDownFs = R"(#version 330 core
uniform sampler2D src;
uniform int scale;
out vec4 o;
void main() { o = texelFetch(src, ivec2(gl_FragCoord.xy) * scale, 0); }
)";
const char *const kUpFs = R"(#version 330 core
uniform sampler2D src;
uniform int scale;
out vec4 o;
void main() { o = texelFetch(src, ivec2(gl_FragCoord.xy) / scale, 0); }
)";
const char *const kUpDepthFs = R"(#version 330 core
uniform sampler2D src;
uniform int scale;
void main() { gl_FragDepth = texelFetch(src, ivec2(gl_FragCoord.xy) / scale, 0).r; }
)";
// Red in halves and back (halve_red).
const char *const kHalveFs = R"(#version 330 core
uniform sampler2D src;
out vec4 o;
void main() { o = vec4(float(128 + (int(texelFetch(src, ivec2(gl_FragCoord.xy), 0).r * 255.0 + 0.5) >> 1)) / 255.0); }
)";
const char *const kDoubleFs = R"(#version 330 core
uniform sampler2D src;
uniform sampler2D low;
out vec4 o;
void main() {
    int h = int(texelFetch(src, ivec2(gl_FragCoord.xy), 0).r * 255.0 + 0.5), r = int(texelFetch(low, ivec2(gl_FragCoord.xy), 0).r * 255.0 + 0.5);
    o = vec4(float(max(h - 128, 0) * 2 + (r & 1)) / 255.0);
}
)";
const char *const kShowFs = R"(#version 330 core
uniform sampler2D src;
uniform vec4 part;                      // which part of it: corner, size
in vec2 at;
out vec4 o;
void main() { o = vec4(texture(src, part.xy + at * part.zw).rgb, 1.0); }
)";

GLuint compile(GLenum kind, const char *text) {
    GLuint s = gl.CreateShader(kind);
    gl.ShaderSource(s, 1, &text, nullptr);
    gl.CompileShader(s);
    GLint ok = 0;
    gl.GetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char msg[2000] = "";
        gl.GetShaderInfoLog(s, sizeof msg, nullptr, msg);
        log_error("gpu: a shader doesn't compile: %s", msg);
        return 0;
    }
    return s;
}

GLuint program(const char *vs, const char *fs) {
    GLuint v = compile(GL_VERTEX_SHADER, vs), f = compile(GL_FRAGMENT_SHADER, fs);
    if (!v || !f) return 0;
    GLuint p = gl.CreateProgram();
    gl.AttachShader(p, v);
    gl.AttachShader(p, f);
    gl.LinkProgram(p);
    GLint ok = 0;
    gl.GetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        char msg[2000] = "";
        gl.GetProgramInfoLog(p, sizeof msg, nullptr, msg);
        log_error("gpu: a program doesn't link: %s", msg);
        return 0;
    }
    return p;
}

struct DrawProgram {
    GLuint id;
    GLint u, size, middle, way;
} draw_prog;
struct CopyProgram {
    GLuint id;
    GLint arg;
} down, up, up_depth, show, halve, twice;

int fine = 1;                   // movies are enlarged with the better filter (gpu_set_fine)
GLuint stream, draw_vao, empty_vao, nearest, smooth, under_tex, shown_tex, tmp_fbo;
int under_w, under_h, shown_w, shown_h;
int scale = 1, max_size = 0;
char card[256];
GpuStats stats;

constexpr int kQueries = 6;
GLuint queries[kQueries];
unsigned query_n;                       // begun so far
bool timing;

GLuint new_texture(GLenum format, int w, int h, GLenum layout, GLenum type, const void *data) {
    GLuint t;
    gl.GenTextures(1, &t);
    gl.BindTexture(GL_TEXTURE_2D, t);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    gl.TexImage2D(GL_TEXTURE_2D, 0, static_cast<GLint>(format), w, h, 0, layout, type, data);
    return t;
}

void attach(GLuint fbo, GLuint colour, GLuint depth) {
    gl.BindFramebuffer(GL_FRAMEBUFFER, fbo);
    gl.FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, colour, 0);
    gl.FramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depth, 0);
    gl.DrawBuffer(colour ? GL_COLOR_ATTACHMENT0 : GL_NONE);
}

// --- Targets -------------------------------------------------------------------------------------

struct Target {
    bool used, depth, stale;            // stale: others wrote into its pages since it was drawn or loaded
    uint32_t bp, bw, psm;
    int w, h;                           // the original's pixels
    GLuint tex;                         // w * scale by h * scale
    GLuint fbo;                         // (colour) with the depth target it was last used with
    int fbo_depth;                      // -1: none, -2: not set up
    bool halved;                        // red is in halves (halve_red)
    GLuint low;                         // red before that: its lowest bit counts
    int npages, across;
    uint16_t pages[512];
    uint32_t gens[512];                 // g_tc_page_gen when the target and memory last agreed, or it was drawn
    int mx0, my0, mx1, my1;             // pages marked as drawn into (in pages, exclusive)
    unsigned last_use;
    GsShape shape;                      // of the picture in it (gs.h)
    unsigned serial;                    // counts the pictures; 0: none was begun in it
    GLuint between;                     // the picture half a step of the game before this one
    bool has_between;
};
constexpr int kTargets = 12;
Target targets[kTargets];
int8_t owner[512];                      // whose picture is newer than memory in this page; -1: nobody's
unsigned use_count;

bool is16(uint32_t psm) { return psm == PSMCT16 || psm == PSMCT16S || psm == PSMZ16 || psm == PSMZ16S; }
bool is24(uint32_t psm) { return psm == PSMCT24 || psm == PSMZ24; }
int index_of(const Target &t) { return static_cast<int>(&t - targets); }

void submit();

// Depths are 32 bits, a float has 24: scenes use the lowest 2^24, menus the highest few, and nothing
// lies between. Both ends keep every whole number, the order stays, and a scene's depths stay linear.
float depth_of(uint32_t z) {
    if (z < 1u << 24) return static_cast<float>(z) / 33554432.0f;
    const uint32_t k = 0xFFFFFFFFu - z;
    return k < 1u << 22 ? 1.0f - static_cast<float>(k) / 16777216.0f : 0.5f;
}
uint32_t from_depth(float d) {
    if (d < 0.5f) return static_cast<uint32_t>(d * 33554432.0f);
    return d > 0.5f ? 0xFFFFFFFFu - static_cast<uint32_t>((1.0f - d) * 16777216.0f) : 1u << 24;
}

// The full-size pass of a copy program from src into a framebuffer that is bound.
void copy_pass(const CopyProgram &p, GLuint src, int w, int h, int s) {
    gl.Disable(GL_SCISSOR_TEST);
    gl.Disable(GL_BLEND);
    gl.ColorMask(1, 1, 1, 1);
    if (&p == &up_depth) {
        gl.Enable(GL_DEPTH_TEST);
        gl.DepthFunc(GL_ALWAYS);
        gl.DepthMask(1);
    } else {
        gl.Disable(GL_DEPTH_TEST);
    }
    gl.Viewport(0, 0, w, h);
    gl.UseProgram(p.id);
    gl.Uniform1i(p.arg, s);
    gl.ActiveTexture(GL_TEXTURE0);
    gl.BindSampler(0, nearest);
    gl.BindTexture(GL_TEXTURE_2D, src);
    gl.BindVertexArray(empty_vao);
    gl.DrawArrays(GL_TRIANGLES, 0, 3);
    gl.BindTexture(GL_TEXTURE_2D, 0);   // the next to be drawn into may be the one that was read here
}

// The game masks the lowest bit of red out in its frames (FBMSK 1), and every layer drawn is cut off to
// what is left. For the card to do the same, a frame drawn that way holds red without that bit: 128 + red / 2,
// so that adding still ends at 255, where the GS ends. (Taking away would have to end at 128, which the
// card doesn't know: that is done by reading back.) The bit itself waits in low.
GLuint half_tex;
int half_w, half_h;
void red_pass(Target &t, const CopyProgram &p, GLuint src) {
    gl.Disable(GL_SCISSOR_TEST);
    gl.Disable(GL_BLEND);
    gl.Disable(GL_DEPTH_TEST);
    gl.ColorMask(1, 0, 0, 0);
    gl.Viewport(0, 0, t.w * scale, t.h * scale);
    gl.UseProgram(p.id);
    gl.ActiveTexture(GL_TEXTURE3);
    gl.BindSampler(3, nearest);
    gl.BindTexture(GL_TEXTURE_2D, t.low);
    gl.ActiveTexture(GL_TEXTURE0);
    gl.BindSampler(0, nearest);
    gl.BindTexture(GL_TEXTURE_2D, src);
    gl.BindVertexArray(empty_vao);
    gl.DrawArrays(GL_TRIANGLES, 0, 3);
    gl.BindTexture(GL_TEXTURE_2D, 0);   // the next to be drawn into may be the one that was read here
    gl.ColorMask(1, 1, 1, 1);
    stats.copies++;
}
void bind_colour(Target &t) {
    gl.BindFramebuffer(GL_FRAMEBUFFER, t.fbo);
    if (t.fbo_depth != -2) return;      // nothing attached yet, or a depth buffer that is gone
    attach(t.fbo, t.tex, 0);
    t.fbo_depth = -1;
}
void halve_red(Target &t) {
    if (t.halved) return;
    bind_colour(t);
    gl.ActiveTexture(GL_TEXTURE0);
    if (!t.low) t.low = new_texture(GL_R8, t.w * scale, t.h * scale, GL_RED, GL_UNSIGNED_BYTE, nullptr);
    gl.BindTexture(GL_TEXTURE_2D, t.low);
    gl.CopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, t.w * scale, t.h * scale);
    red_pass(t, halve, t.low);
    t.halved = true;
}
void whole_red(Target &t) {
    if (!t.halved) return;
    bind_colour(t);
    gl.ActiveTexture(GL_TEXTURE0);
    if (half_w < t.w * scale || half_h < t.h * scale) {
        if (half_tex) gl.DeleteTextures(1, &half_tex);
        half_w = std::max(half_w, t.w * scale);
        half_h = std::max(half_h, t.h * scale);
        half_tex = new_texture(GL_R8, half_w, half_h, GL_RED, GL_UNSIGNED_BYTE, nullptr);
    }
    gl.BindTexture(GL_TEXTURE_2D, half_tex);
    gl.CopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, t.w * scale, t.h * scale);
    red_pass(t, twice, half_tex);
    t.halved = false;
}

void unmark(Target &t) { t.mx0 = t.my0 = 1 << 20; t.mx1 = t.my1 = 0; }

int page_height(uint32_t psm) { return is16(psm) ? 64 : 32; }

// The buffer read or written page by page between memory and a w * h picture of whole numbers.
template <class F> void each_pixel(const Target &t, int page, F f) {
    const int lay = gs_layout(t.psm), ph = page_height(t.psm);
    const int x0 = page % t.across * 64, y0 = page / t.across * ph;
    const uint32_t mask = lay == GS_L32 ? GS_MEM_BYTES / 4 - 1 : GS_MEM_BYTES / 2 - 1;
    for (int y = y0; y < std::min(y0 + ph, t.h); y++) {
        int cls;
        const uint32_t row = gs_row(lay, t.bp, t.bw, static_cast<uint32_t>(y), &cls);
        for (int x = x0; x < x0 + 64; x++) f((row + gs_xtab[lay][0][x]) & mask, static_cast<size_t>(y) * t.w + x);
    }
}

uint32_t scratch[2048 * 1024];

// Its newer pages into memory.
void write_back(Target &t) {
    const int me = index_of(t);
    bool any = false;
    for (int i = 0; i < t.npages; i++) any = any || owner[t.pages[i]] == me;
    if (!any) return;
    submit();
    whole_red(t);
    GLuint tmp = t.depth ? new_texture(GL_R32F, t.w, t.h, GL_RED, GL_FLOAT, nullptr)
                         : new_texture(GL_RGBA8, t.w, t.h, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    attach(tmp_fbo, tmp, 0);
    copy_pass(down, t.tex, t.w, t.h, scale);
    gl.ReadPixels(0, 0, t.w, t.h, t.depth ? GL_RED : GL_RGBA, t.depth ? GL_FLOAT : GL_UNSIGNED_BYTE, scratch);
    gl.DeleteTextures(1, &tmp);
    stats.readbacks++;
    for (int i = 0; i < t.npages; i++) {
        const uint32_t p = t.pages[i];
        if (owner[p] != me) continue;
        owner[p] = -1;
        each_pixel(t, i, [&](uint32_t a, size_t n) {
            uint32_t v = scratch[n];
            if (t.depth) {
                float z;
                memcpy(&z, &v, 4);
                v = from_depth(z);
                if (is16(t.psm)) gs_mem.h[a] = static_cast<uint16_t>(v);
                else if (is24(t.psm)) gs_mem.w[a] = (gs_mem.w[a] & 0xFF000000u) | (v & 0xFFFFFF);
                else gs_mem.w[a] = v;
            } else if (is16(t.psm)) {
                gs_mem.h[a] = static_cast<uint16_t>((v >> 3 & 31) | (v >> 11 & 31) << 5 | (v >> 19 & 31) << 10 | (v >> 31) << 15);
            } else if (is24(t.psm)) {
                gs_mem.w[a] = (gs_mem.w[a] & 0xFF000000u) | (v & 0xFFFFFF);
            } else {
                gs_mem.w[a] = v;
            }
        });
        t.gens[i] = g_tc_page_gen[p];
    }
    unmark(t);
}

// All of it from memory.
void load(Target &t) {
    submit();
    write_back(t);
    for (int i = 0; i < t.npages; i++) {
        const uint32_t p = t.pages[i];
        if (owner[p] >= 0) write_back(targets[owner[p]]);
    }
    for (int i = 0; i < t.npages; i++) {
        each_pixel(t, i, [&](uint32_t a, size_t n) {
            uint32_t v = is16(t.psm) ? gs_mem.h[a] : gs_mem.w[a];
            if (t.depth) {
                if (is24(t.psm)) v &= 0xFFFFFF;
                const float z = depth_of(v);
                memcpy(&v, &z, 4);
            } else if (is16(t.psm)) {
                v = (v & 31) << 3 | (v >> 5 & 31) << 11 | (v >> 10 & 31) << 19 | (v >> 15) << 31;
            }
            scratch[n] = v;
        });
        t.gens[i] = g_tc_page_gen[t.pages[i]];
    }
    GLuint tmp = t.depth ? new_texture(GL_R32F, t.w, t.h, GL_RED, GL_FLOAT, scratch)
                         : new_texture(GL_RGBA8, t.w, t.h, GL_RGBA, GL_UNSIGNED_BYTE, scratch);
    attach(tmp_fbo, t.depth ? 0 : t.tex, t.depth ? t.tex : 0);
    copy_pass(t.depth ? up_depth : up, tmp, t.w * scale, t.h * scale, scale);
    gl.DeleteTextures(1, &tmp);
    stats.loads++;
    t.stale = t.halved = false;
    unmark(t);
}

void forget(Target &t) {
    if (!t.used) return;
    write_back(t);
    submit();
    if (t.fbo) gl.DeleteFramebuffers(1, &t.fbo);
    gl.DeleteTextures(1, &t.tex);
    if (t.low) gl.DeleteTextures(1, &t.low);
    if (t.between) gl.DeleteTextures(1, &t.between);
    for (Target &o : targets)
        if (o.used && t.depth && o.fbo_depth == index_of(t)) o.fbo_depth = -2;  // attached to nothing that exists
    t.used = false;
}

Target *find(uint32_t bp, uint32_t bw, uint32_t psm, bool depth) {
    for (Target &t : targets)
        if (t.used && t.depth == depth && t.bp == bp && t.bw == bw && gs_layout(t.psm) == gs_layout(psm)) return &t;
    return nullptr;
}

// The target for a buffer, at least h rows of it.
Target *target_for(uint32_t bp, uint32_t bw, uint32_t psm, bool depth, int h) {
    h = std::min((h + 31) & ~31, 1024);
    Target *t = find(bp, bw, psm, depth);
    if (t && t->h < h) {
        forget(*t);
        t = nullptr;
    }
    if (!t) {
        for (Target &c : targets)
            if (!c.used) { t = &c; break; }
        if (!t) {
            t = &targets[0];
            for (Target &c : targets)
                if (c.last_use < t->last_use) t = &c;
            forget(*t);
        }
        *t = Target();
        t->used = t->stale = true;
        t->depth = depth;
        t->bp = bp;
        t->bw = bw;
        t->w = static_cast<int>(bw * 64);
        t->h = h;
        t->psm = psm;
        t->fbo_depth = -2;
        t->across = static_cast<int>(bw);
        const int down_n = (h + page_height(psm) - 1) / page_height(psm);
        t->npages = std::min(t->across * down_n, 512);
        for (int i = 0; i < t->npages; i++) t->pages[i] = static_cast<uint16_t>((bp / 32 + static_cast<uint32_t>(i)) & 511);
        unmark(*t);
        t->tex = depth ? new_texture(GL_DEPTH_COMPONENT32F, t->w * scale, h * scale, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr)
                       : new_texture(GL_RGBA8, t->w * scale, h * scale, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        if (!depth) gl.GenFramebuffers(1, &t->fbo);
    }
    t->psm = psm;                       // 32 or 24 bits: the same picture
    t->last_use = ++use_count;
    return t;
}

// Whether others wrote into it: then it has to be loaded before it's used.
bool check(Target &t) {
    const int me = index_of(t);
    for (int i = 0; i < t.npages && !t.stale; i++) {
        const uint32_t p = t.pages[i];
        if (owner[p] != me && (owner[p] >= 0 || g_tc_page_gen[p] != t.gens[i])) t.stale = true;
    }
    return !t.stale;
}

// Pixels x0..x1, y0..y1 (exclusive) of it are drawn: those pages are newer than memory now.
void mark(Target &t, int x0, int y0, int x1, int y1) {
    const int ys = is16(t.psm) ? 6 : 5;
    x0 >>= 6; x1 = (x1 + 63) >> 6; y0 >>= ys; y1 = (y1 + (1 << ys) - 1) >> ys;
    if (x0 >= t.mx0 && x1 <= t.mx1 && y0 >= t.my0 && y1 <= t.my1) return;
    if (t.mx1 > t.mx0) {                // a rectangle round both
        x0 = std::min(x0, t.mx0); y0 = std::min(y0, t.my0);
        x1 = std::max(x1, t.mx1); y1 = std::max(y1, t.my1);
    }
    const int8_t me = static_cast<int8_t>(index_of(t));
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++) {
            const int i = y * t.across + x;
            if (x >= t.across || i >= t.npages) continue;
            const uint32_t p = t.pages[i];
            if (owner[p] >= 0 && owner[p] != me) unmark(targets[owner[p]]);
            owner[p] = me;
            t.gens[i] = ++g_tc_page_gen[p];
        }
    t.mx0 = x0; t.my0 = y0; t.mx1 = x1; t.my1 = y1;
}

// --- The queue -----------------------------------------------------------------------------------

struct Vertex {
    float x, y, z;
    uint8_t rgba[4];
    float s, t, q, fog;
    int32_t uv[4];                      // sprites, see the shader
    int16_t first[4];
    float was[6];                       // x, y, z, s, t, q a step of the game ago
};
static_assert(sizeof(Vertex) == 80, "as the vertex array says");

struct Command {
    uint32_t first, count;
    int colour, depth;                  // targets; depth -1: none
    int picture;                        // the target used as a texture, or -1
    GLuint image;
    int32_t u[10][4];
    uint8_t write_rgb, write_a, write_z, blend, equation, feedback, halved;
    GLenum zfunc;
    float wide;                         // how much wider than 4:3 its picture is
    int32_t scissor[4];                 // x, y, width, height
    int32_t box[4];                     // (feedback) what it covers, the same
};

constexpr uint32_t kMaxVertices = 1 << 18, kMaxCommands = 1 << 14;     // a whole picture, if it can be
Vertex vertices[kMaxVertices];
Command commands[kMaxCommands];
uint32_t nvertices, ncommands;

GsState now;                            // the state of the primitives that follow
Command base;                           // the command it makes
bool fresh;                             // no primitive was drawn with it yet
int last_mode;
bool never;                             // nothing can pass its depth test
float wide = 1;                         // GS_WIDE: the picture's width against 4:3's; 1: as the original
float middle = 256;                     // of the frame, in the original's pixels
int32_t left_end, right_end;            // the original's columns that can be seen (exclusive), beyond its own if wide

void see();

// Where a column of the original's lies in the picture: a wide one shows more of them in the same width.
inline float column(float x) { return wide == 1 ? x : (x - middle) / wide + middle; }

void begin_timing() {
    if (timing) return;
    gl.BeginQuery(GL_TIME_ELAPSED, queries[query_n % kQueries]);
    timing = true;
}
void end_timing() {
    if (!timing) return;
    gl.EndQuery(GL_TIME_ELAPSED);
    timing = false;
    query_n++;
    if (query_n < kQueries) return;     // the oldest one is asked for its result, if it has one
    GLint ready = 0;
    gl.GetQueryObjectiv(queries[query_n % kQueries], GL_QUERY_RESULT_AVAILABLE, &ready);
    if (ready) {
        GLuint64 ns = 0;
        gl.GetQueryObjectui64v(queries[query_n % kQueries], GL_QUERY_RESULT, &ns);
        stats.ms = static_cast<double>(ns) * 1e-6;
    }
}

void bind_target(const Command &c) {
    Target &t = targets[c.colour];
    if (t.fbo_depth != c.depth) {
        attach(t.fbo, t.tex, c.depth >= 0 ? targets[c.depth].tex : 0);
        t.fbo_depth = c.depth;
        if (gl.CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            static bool told;
            if (!told) log_error("gpu: the card can't draw into this pair of buffers (%dx%d)", t.w * scale, t.h * scale);
            told = true;
        }
    } else {
        gl.BindFramebuffer(GL_FRAMEBUFFER, t.fbo);
    }
    gl.Viewport(0, 0, t.w * scale, t.h * scale);
    gl.Uniform4f(draw_prog.size, static_cast<float>(scale), 2.0f / static_cast<float>(t.w * scale), 2.0f / static_cast<float>(t.h * scale), c.wide);
    gl.Uniform1f(draw_prog.middle, static_cast<float>(t.w) / 2);
}

// The part of the target the primitive covers, copied for the shader to read.
void copy_under(const Command &c) {
    const Target &t = targets[c.colour];
    gl.ActiveTexture(GL_TEXTURE2);
    if (under_w < t.w * scale || under_h < t.h * scale) {
        if (under_tex) gl.DeleteTextures(1, &under_tex);
        under_w = std::max(under_w, t.w * scale);
        under_h = std::max(under_h, t.h * scale);
        under_tex = new_texture(GL_RGBA8, under_w, under_h, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    }
    gl.BindTexture(GL_TEXTURE_2D, under_tex);
    gl.CopyTexSubImage2D(GL_TEXTURE_2D, 0, c.box[0], c.box[1], c.box[0], c.box[1], c.box[2], c.box[3]);
    stats.copies++;
}

// --- Pictures between two steps of the game ---
// The game takes 30 steps a second. Shown at 60, every second picture lies half way between two of them: what is queued for a
// picture is drawn twice, first with every vertex half way from its place a step ago (vu1.cpp), and that one is kept beside
// the real one and shown first. Only when all of a picture was queued at once, which is the rule.
bool between_wanted;
bool begin_here;                        // the next command begins a picture
int begun = -1;                         // the command that began one
int begun_in;                           // its target
unsigned serials;
const Target *show_between;             // this v-blank shows the one between of this target

void run_commands(uint32_t from, uint32_t to, float way);
void keep_between(Target &t);

void submit() {
    if (ncommands == 0) {
        nvertices = 0;
        return;
    }
    begin_timing();
    gl.BindBuffer(GL_ARRAY_BUFFER, stream);
    gl.BufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(nvertices * sizeof(Vertex)), vertices, GL_STREAM_DRAW);
    for (GLuint i = 0; i < 4; i++) gl.BindSampler(i, nearest);
    const uint32_t start = begun >= 0 ? static_cast<uint32_t>(begun) : 0;
    if (begun >= 0) {
        run_commands(0, start, 1.0f);
        Target &t = targets[begun_in];
        t.has_between = between_wanted && !vu1_cut();
        if (t.has_between) {
            run_commands(start, ncommands, 0.5f);
            keep_between(t);
            stats.between++;
        }
    } else {                            // more of a picture that is under way: the one between lacks it
        for (uint32_t i = 0; i < ncommands; i++) targets[commands[i].colour].has_between = false;
    }
    run_commands(start, ncommands, 1.0f);
    begun = -1;
    ncommands = nvertices = 0;
    fresh = true;
}

void run_commands(uint32_t from, uint32_t to, float way) {
    const Command *old = nullptr;       // the one before, whose settings stand
    bool pictured = true;               // a target is bound as a texture (it may be drawn into next)
    for (uint32_t i = from; i < to; i++) {
        const Command &c = commands[i];
        if (c.count == 0) continue;
        Target &t = targets[c.colour];
        if (c.picture >= 0 && targets[c.picture].halved) {
            whole_red(targets[c.picture]);
            old = nullptr;
        }
        if ((c.write_rgb || c.feedback) && t.halved != static_cast<bool>(c.halved)) {
            if (c.halved) halve_red(t);
            else whole_red(t);
            old = nullptr;
        }
        if (!old) {
            gl.BindVertexArray(draw_vao);
            gl.UseProgram(draw_prog.id);
            gl.Uniform1f(draw_prog.way, way);
            gl.Enable(GL_SCISSOR_TEST);
        }
        if (c.halved && (!old || !old->halved || c.colour != old->colour)) {
            gl.ActiveTexture(GL_TEXTURE3);
            gl.BindTexture(GL_TEXTURE_2D, t.low);
        }
        if (!old || c.colour != old->colour || c.depth != old->depth || c.wide != old->wide) bind_target(c);
        if (!old || memcmp(c.scissor, old->scissor, sizeof c.scissor) != 0) gl.Scissor(c.scissor[0], c.scissor[1], c.scissor[2], c.scissor[3]);
        if (!old || memcmp(c.u, old->u, sizeof c.u) != 0) gl.Uniform4iv(draw_prog.u, 10, &c.u[0][0]);
        if (c.image && (!old || c.image != old->image)) {
            gl.ActiveTexture(GL_TEXTURE0);
            gl.BindTexture(GL_TEXTURE_2D, c.image);
        }
        if (c.picture >= 0 || pictured) {
            gl.ActiveTexture(GL_TEXTURE1);
            gl.BindTexture(GL_TEXTURE_2D, c.picture >= 0 ? targets[c.picture].tex : 0);
            pictured = c.picture >= 0;
        }
        if (!old || c.write_rgb != old->write_rgb || c.write_a != old->write_a)
            gl.ColorMask(c.write_rgb, c.write_rgb, c.write_rgb, c.write_a);
        if (c.depth >= 0) {
            gl.Enable(GL_DEPTH_TEST);
            gl.DepthFunc(c.zfunc);
            gl.DepthMask(c.write_z);
        } else {
            gl.Disable(GL_DEPTH_TEST);
        }
        if (c.blend) {
            static const GLenum eq[3] = {GL_FUNC_ADD, GL_FUNC_SUBTRACT, GL_FUNC_REVERSE_SUBTRACT};
            gl.Enable(GL_BLEND);
            gl.BlendEquationSeparate(eq[c.equation], GL_FUNC_ADD);
            gl.BlendFuncSeparate(GL_ONE, GL_SRC1_COLOR, GL_ONE, GL_ZERO);
        } else {
            gl.Disable(GL_BLEND);
        }
        if (c.feedback) copy_under(c);
        gl.DrawArrays(GL_TRIANGLES, static_cast<GLint>(c.first), static_cast<GLsizei>(c.count));
        stats.draws++;
        old = &c;
    }
}

// The picture just drawn goes beside its target.
void keep_between(Target &t) {
    whole_red(t);
    gl.ActiveTexture(GL_TEXTURE0);
    if (!t.between) t.between = new_texture(GL_RGBA8, t.w * scale, t.h * scale, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    attach(tmp_fbo, t.tex, 0);
    gl.BindTexture(GL_TEXTURE_2D, t.between);
    gl.CopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, t.w * scale, t.h * scale);
}

// --- Primitives ----------------------------------------------------------------------------------

// What a primitive writes, and whether the shader tests its alpha.
enum Mode { TESTED, ALL, NO_Z, ONLY_Z, ONLY_RGB, FAILED_NO_Z, FAILED_ONLY_Z, FAILED_ONLY_RGB };

bool alpha_passes(const GsState &d, int a) {
    switch (d.atst) {
    case 0: return false;
    case 1: return true;
    case 2: return a < d.aref;
    case 3: return a <= d.aref;
    case 4: return a == d.aref;
    case 5: return a >= d.aref;
    case 6: return a > d.aref;
    default: return a != d.aref;
    }
}

struct Box { int x0, y0, x1, y1; };     // the original's pixels, exclusive

// Room for n more vertices drawn in this mode; box: what they can touch; covers: every pixel of it.
Vertex *add(int mode, uint32_t n, const Box &box, bool covers) {
    const bool room = nvertices + n <= kMaxVertices && ncommands < kMaxCommands;
    if (!room) submit();
    if (fresh || mode != last_mode || base.feedback || ncommands == 0) {
        // new command: its targets have to hold what is in memory
        Target &c = targets[base.colour];
        const bool rgb = mode != ONLY_Z && mode != FAILED_ONLY_Z, z = mode == TESTED || mode == ALL || mode == ONLY_Z || mode == FAILED_ONLY_Z;
        auto whole = [&](const Target &t) { return covers && mode == ALL && box.x0 <= 0 && box.y0 <= 0 && box.x1 >= t.w && box.y1 >= t.h; };
        if (rgb && !check(c)) {
            if (whole(c) && base.write_rgb && base.write_a && !base.blend && !base.feedback && !base.halved) c.stale = false;
            else load(c);
        }
        if (base.depth >= 0) {
            Target &t = targets[base.depth];
            if (!check(t)) {
                if (whole(t) && base.write_z && base.zfunc == GL_ALWAYS) t.stale = false;
                else load(t);
            }
        }
        if (begin_here) {
            begun = static_cast<int>(ncommands);
            begun_in = base.colour;
            begin_here = false;
        }
        Command &k = commands[ncommands++];
        k = base;
        k.first = nvertices;
        k.count = 0;
        if (mode != TESTED) k.u[5][0] = mode >= FAILED_NO_Z ? now.atst | 8 : 1;
        if (!z) k.write_z = 0;
        if (!rgb) k.write_rgb = k.write_a = 0;
        if (mode == ONLY_RGB || mode == FAILED_ONLY_RGB) k.write_a = 0;
        if (k.feedback) {
            k.box[0] = box.x0 * scale;
            k.box[1] = box.y0 * scale;
            k.box[2] = (box.x1 - box.x0) * scale;
            k.box[3] = (box.y1 - box.y0) * scale;
        }
        fresh = false;
        last_mode = mode;
    }
    Command &k = commands[ncommands - 1];
    if (k.write_rgb || k.write_a) mark(targets[k.colour], box.x0, box.y0, box.x1, box.y1);
    if (k.depth >= 0 && k.write_z) mark(targets[k.depth], box.x0, box.y0, box.x1, box.y1);
    k.count += n;
    Vertex *v = vertices + nvertices;
    nvertices += n;
    stats.primitives++;
    return v;
}

// A primitive with everything the alpha test can ask for: once, or once for the pixels that pass it
// and once for the others. alpha: its alpha when that is the same all over, else -1.
template <class F> void draw(uint32_t n, const Box &box, bool covers, int alpha, F make) {
    static const Mode failed[4] = {ALL, NO_Z, ONLY_Z, ONLY_RGB};
    int first = ALL, second = -1;
    if (now.ate && now.atst != 1) {
        if (alpha >= 0) {
            if (!alpha_passes(now, alpha)) {
                if (now.afail == 0) return;
                first = failed[now.afail];
            }
        } else {
            first = TESTED;
            if (now.afail) second = failed[now.afail] + (FAILED_NO_Z - NO_Z);
        }
    }
    make(add(first, n, box, covers));
    if (second >= 0) make(add(second, n, box, false));
}

bool clip(Box &b) {
    b.x0 = std::max(b.x0, left_end);
    b.y0 = std::max(b.y0, now.sy0);
    b.x1 = std::min(b.x1, right_end);
    b.y1 = std::min({b.y1, now.sy1 + 1, targets[base.colour].h});
    return b.x0 < b.x1 && b.y0 < b.y1;
}
// A box of the original's pixels to the ones it touches in the picture.
Box in_picture(Box b) {
    if (wide == 1) return b;
    const int w = targets[base.colour].w;
    b.x0 = std::clamp(static_cast<int>(std::floor(column(static_cast<float>(b.x0)))), 0, w - 1);
    b.x1 = std::clamp(static_cast<int>(std::ceil(column(static_cast<float>(b.x1)))), b.x0 + 1, w);
    return b;
}

void triangle(const GsVertex *a, const GsVertex *b, const GsVertex *c) {
    const GsVertex *v[3] = {a, b, c};
    if (never) return;
    const int64_t x1 = b->x - a->x, y1 = b->y - a->y, x2 = c->x - a->x, y2 = c->y - a->y;
    if (x1 * y2 == x2 * y1 && !between_wanted) return;
    // at the original's resolution one that lies between the pixels' corners draws nothing; at a higher one it still has
    // pixels of its own (faces are full of such small ones)
    const int32_t up = scale > 1 || between_wanted ? 0 : 15;
    Box box = {((std::min({a->x, b->x, c->x}) - now.ofx) + up) >> 4, ((std::min({a->y, b->y, c->y}) - now.ofy) + up) >> 4,
               ((std::max({a->x, b->x, c->x}) - now.ofx) >> 4) + 1, ((std::max({a->y, b->y, c->y}) - now.ofy) >> 4) + 1};
    if (between_wanted) {               // and on its way there
        box.x0 = std::min(box.x0, (std::min({a->was.x, b->was.x, c->was.x}) - now.ofx) >> 4);
        box.y0 = std::min(box.y0, (std::min({a->was.y, b->was.y, c->was.y}) - now.ofy) >> 4);
        box.x1 = std::max(box.x1, ((std::max({a->was.x, b->was.x, c->was.x}) - now.ofx) >> 4) + 1);
        box.y1 = std::max(box.y1, ((std::max({a->was.y, b->was.y, c->was.y}) - now.ofy) >> 4) + 1);
    }
    if (!clip(box)) return;
    const bool gouraud = now.attr & 1;
    const bool own_alpha = !now.tme || !now.tcc;
    const int alpha = own_alpha && (!gouraud || (a->a == b->a && b->a == c->a)) ? c->a : -1;
    draw(3, in_picture(box), false, alpha, [&](Vertex *o) {
        for (int i = 0; i < 3; i++, o++) {
            const GsVertex &p = *v[i], &col = gouraud ? p : *c;
            o->x = column(static_cast<float>(p.x - now.ofx) / 16.0f);
            o->y = static_cast<float>(p.y - now.ofy) / 16.0f;
            o->z = depth_of(p.z);
            o->rgba[0] = col.r; o->rgba[1] = col.g; o->rgba[2] = col.b; o->rgba[3] = col.a;
            if (now.fst) {
                o->s = static_cast<float>(p.u);
                o->t = static_cast<float>(p.v);
                o->q = 1;
            } else {
                o->s = p.s * static_cast<float>(now.tw * 16);
                o->t = p.t * static_cast<float>(now.th * 16);
                o->q = p.q;
            }
            o->fog = p.f;
            o->first[2] = -1;
            o->was[0] = column(static_cast<float>(p.was.x - now.ofx) / 16.0f);
            o->was[1] = static_cast<float>(p.was.y - now.ofy) / 16.0f;
            o->was[2] = depth_of(static_cast<uint32_t>(std::max(p.was.z, 0)));
            if (now.fst) {
                o->was[3] = o->s;
                o->was[4] = o->t;
                o->was[5] = 1;
            } else {
                o->was[3] = p.was.s * static_cast<float>(now.tw * 16);
                o->was[4] = p.was.t * static_cast<float>(now.th * 16);
                o->was[5] = p.was.q;
            }
        }
    });
}

void quad(Vertex *o, const Vertex &a, const Vertex &b, const Vertex &c, const Vertex &d) {
    o[0] = a; o[1] = b; o[2] = c;
    o[3] = c; o[4] = b; o[5] = d;
    for (int i = 0; i < 6; i++) {       // flat things don't move between two steps
        const float was[6] = {o[i].x, o[i].y, o[i].z, o[i].s, o[i].t, o[i].q};
        memcpy(o[i].was, was, sizeof was);
    }
}

// A picture is begun: all of it cleared. From here on it has the shape asked for (gs.h).
void begin_picture() {
    Target &t = targets[base.colour];
    if (begin_here || (begun >= 0 && begun_in == base.colour)) return;          // the game clears twice
    if (begun >= 0) return;                                                     // a buffer beside it (the shadows')
    if (t.bp != 0 && t.bp != 0xE00) return;
    t.shape = gs_shape;
    t.serial = ++serials;
    begin_here = true;
    fresh = true;
    const float w = gs_shape.kind == GS_WIDE ? static_cast<float>(gs_shape.ratio) / 1000.0f : 1.0f;
    if (w == wide) return;
    wide = w;
    see();
    base.wide = wide;
    fresh = true;
}

void sprite(const GsVertex *v0, const GsVertex *v1) {
    if (never) return;
    int32_t X0 = v0->x - now.ofx, Y0 = v0->y - now.ofy, X1 = v1->x - now.ofx, Y1 = v1->y - now.ofy;
    if (X1 == X0 || Y1 == Y0) return;
    float s0, t0, s1, t1;               // as gsr_sprite has it, to the last bit
    if (now.fst) {
        s0 = static_cast<float>(v0->u) / 16.0f; t0 = static_cast<float>(v0->v) / 16.0f;
        s1 = static_cast<float>(v1->u) / 16.0f; t1 = static_cast<float>(v1->v) / 16.0f;
    } else {                            // sprites take Q from the second vertex
        const float w = static_cast<float>(now.tw) / v1->q, h = static_cast<float>(now.th) / v1->q;
        s0 = v0->s * w; t0 = v0->t * h; s1 = v1->s * w; t1 = v1->t * h;
    }
    if (X0 > X1) { std::swap(X0, X1); std::swap(s0, s1); }
    if (Y0 > Y1) { std::swap(Y0, Y1); std::swap(t0, t1); }
    Box box = {(X0 + 15) >> 4, (Y0 + 15) >> 4, (X1 + 15) >> 4, (Y1 + 15) >> 4};
    int32_t uv[4] = {0, 0, 0, 0};
    const Box own = box;
    const int width = targets[base.colour].w;
    const bool across = own.x0 <= 0 && own.x1 >= width;
    if (v1->z == 0 && across && !now.tme) begin_picture();
    // what covers the whole width goes on doing so: clearing, fades, bars, the menus' background, buffers laid over the picture
    // (depth 0); so do the menus' black edges, upright at both ends. A strip that ends at an edge still reaches it.
    const bool edge = !now.tme && (own.x0 <= 0 || own.x1 >= width) && own.y0 <= 0 && own.y1 >= targets[base.colour].h && own.x1 - own.x0 < 32;
    const bool stays = wide == 1 || v1->z == 0 || across || edge;
    const bool to_left = !stays && own.x0 == 0 && own.x1 >= 64, to_right = !stays && own.x1 == width && own.x0 <= width - 64;
    if (stays) {
        box.x0 = std::max(box.x0, 0);
        box.x1 = std::min(box.x1, width);
        if (wide == 1 ? !clip(box) : (box.y0 = std::max(box.y0, now.sy0), box.y1 = std::min({box.y1, now.sy1 + 1, targets[base.colour].h}), box.x0 >= box.x1 || box.y0 >= box.y1)) return;
    } else if (!clip(box)) {
        return;
    }
    if (now.tme) {
        const float du = (s1 - s0) / static_cast<float>(X1 - X0) * 16.0f, dv = (t1 - t0) / static_cast<float>(Y1 - Y0) * 16.0f;
        float ub = s0 + du * (static_cast<float>(own.x0 * 16 - X0) / 16.0f), vb = t0 + dv * (static_cast<float>(own.y0 * 16 - Y0) / 16.0f);
        if (own.x0 < box.x0) ub += du * static_cast<float>(box.x0 - own.x0);
        if (own.y0 < box.y0) vb += dv * static_cast<float>(box.y0 - own.y0);
        uv[0] = static_cast<int32_t>(ub * 65536.0f); uv[1] = static_cast<int32_t>(vb * 65536.0f);
        uv[2] = static_cast<int32_t>(du * 65536.0f); uv[3] = static_cast<int32_t>(dv * 65536.0f);
    }
    const bool own_alpha = !now.tme || !now.tcc;
    Box seen = stays ? box : in_picture(box);
    if (to_left) seen.x0 = 0;
    if (to_right) seen.x1 = width;
    draw(6, seen, stays, own_alpha ? v1->a : -1, [&](Vertex *o) {
        Vertex a;
        a.z = depth_of(v1->z);
        a.rgba[0] = v1->r; a.rgba[1] = v1->g; a.rgba[2] = v1->b; a.rgba[3] = v1->a;
        static const bool holes = getenv("OUTBREAK_HOLES") != nullptr;     // tests: what nothing is drawn on shows in pink
        if (holes && v1->z == 0 && across && !now.tme) a.rgba[0] = a.rgba[2] = 255, a.rgba[1] = 0;
        a.s = a.t = 0; a.q = 1;
        a.fog = v1->f;
        memcpy(a.uv, uv, sizeof uv);
        a.first[0] = static_cast<int16_t>(box.x0); a.first[1] = static_cast<int16_t>(box.y0);
        a.first[2] = static_cast<int16_t>(box.x1 - 1); a.first[3] = static_cast<int16_t>(box.y1 - 1);
        // whole ones of the original's pixels: menus are put together from sprites that end anywhere between two
        a.x = static_cast<float>(own.x0); a.y = static_cast<float>(own.y0);
        Vertex b = a, c = a, d = a;
        b.x = d.x = static_cast<float>(own.x1);
        if (!stays) {
            a.x = c.x = to_left ? 0 : column(a.x);
            b.x = d.x = to_right ? static_cast<float>(width) : column(b.x);
            for (Vertex *p : {&a, &b, &c, &d}) p->first[1] = static_cast<int16_t>(p->first[1] + 4096);
        }
        c.y = d.y = static_cast<float>(own.y1);
        quad(o, a, b, c, d);
    });
}

// A line one of the original's pixels thick, in the second end's colour (as gs.c draws them).
void line(const GsState *, const GsVertex *a, const GsVertex *b) {
    if (never) return;
    const int32_t x0 = (a->x - now.ofx + 8) >> 4, y0 = (a->y - now.ofy + 8) >> 4, x1 = (b->x - now.ofx + 8) >> 4, y1 = (b->y - now.ofy + 8) >> 4;
    const int32_t dx = std::abs(x1 - x0), dy = std::abs(y1 - y0);
    if (dx == 0 && dy == 0) return;
    // the last pixel isn't drawn: backwards, the line starts a pixel further on
    float ax = static_cast<float>(x0), ay = static_cast<float>(y0), bx = static_cast<float>(x1), by = static_cast<float>(y1);
    const float sx = x1 > x0 ? 1.0f : -1.0f, sy = y1 > y0 ? 1.0f : -1.0f;
    float ox = 0, oy = 0;               // across the line
    if (dx >= dy) {
        const float step = (by - ay) / static_cast<float>(dx);
        if (sx < 0) { ax += 1; bx += 1; ay -= step; by -= step; }
        if (dy) { ay -= 1.0f - 1.0f / 32; by -= 1.0f - 1.0f / 32; }     // y is cut off to a whole one
        if (dy && sy < 0) { ay += 1.0f - 1.0f / 16; by += 1.0f - 1.0f / 16; }
        oy = 1;
    } else {
        const float step = (bx - ax) / static_cast<float>(dy);
        if (sy < 0) { ay += 1; by += 1; ax -= step; bx -= step; }
        if (dx) { ax -= 1.0f - 1.0f / 32; bx -= 1.0f - 1.0f / 32; }
        if (dx && sx < 0) { ax += 1.0f - 1.0f / 16; bx += 1.0f - 1.0f / 16; }
        ox = 1;
    }
    Box box = {static_cast<int>(std::floor(std::min(ax, bx))), static_cast<int>(std::floor(std::min(ay, by))),
               static_cast<int>(std::ceil(std::max(ax, bx) + ox)) + 1, static_cast<int>(std::ceil(std::max(ay, by) + oy)) + 1};
    if (!clip(box)) return;
    const bool across = std::min(x0, x1) <= 0 && std::max(x0, x1) >= targets[base.colour].w;
    if (wide != 1 && !across) {         // a line upright gets a little thinner
        ax = column(ax);
        bx = column(bx);
    }
    draw(6, across ? Box{0, box.y0, targets[base.colour].w, box.y1} : in_picture(box), false, now.tme ? -1 : b->a, [&](Vertex *o) {
        Vertex p;
        p.x = ax; p.y = ay; p.z = depth_of(b->z);
        p.rgba[0] = b->r; p.rgba[1] = b->g; p.rgba[2] = b->b; p.rgba[3] = b->a;
        p.s = p.t = 0; p.q = 1; p.fog = 255;
        p.first[2] = -1;
        Vertex q = p, r = p, s = p;
        q.x = bx; q.y = by;
        r.x = ax + ox; r.y = ay + oy;
        s.x = bx + ox; s.y = by + oy;
        quad(o, p, q, r, s);
    });
}

// --- State ---------------------------------------------------------------------------------------

// What of the drawing area can be seen: the columns, and the card's scissor. All of the original's width is all of a wide one.
void see() {
    const int w = targets[base.colour].w;
    left_end = now.sx0;
    right_end = std::min(now.sx1 + 1, w);
    float x0 = static_cast<float>(now.sx0), x1 = static_cast<float>(now.sx1 + 1);
    if (wide != 1) {
        middle = static_cast<float>(w) / 2;
        const int more = static_cast<int>(std::ceil(middle * (wide - 1)));
        if (left_end <= 0) left_end = -more;
        else x0 = column(x0);
        if (right_end >= w) right_end = w + more;
        else x1 = column(x1);
    }
    base.scissor[0] = static_cast<int>(std::floor(x0 * static_cast<float>(scale)));
    base.scissor[1] = now.sy0 * scale;
    base.scissor[2] = static_cast<int>(std::ceil(x1 * static_cast<float>(scale))) - base.scissor[0];
    base.scissor[3] = (now.sy1 + 1 - now.sy0) * scale;
}

// A mask that keeps some bits of a channel and not others. Not the one of 1 that the game sets for its
// frames, red's lowest bit: it would have every pixel read back, and the shader can do without (halve_red).
bool odd_mask(uint32_t mask, uint32_t psm) {
    if (mask == 1) return false;
    for (int i = 0; i < 32; i += 8) {
        const uint32_t care = is16(psm) ? (i == 24 ? 0x80u : 0xF8u) : 0xFFu, m = mask >> i & care;
        if (m != 0 && m != care && !(i == 24 && is24(psm))) return true;
    }
    return false;
}

int supports(const GsState *d) {
    GsState c = *d;
    if (d->target) c.tme = 0;           // (gsr_supports asks for the decoded texture)
    if (!gsr_supports(&c)) return 0;
    if (d->fbw == 0 || static_cast<int>(d->fbw * 64) > 2048 || static_cast<int>(d->fbw) * 64 * scale > max_size) return 0;
    if (d->sy1 < d->sy0 || d->sx1 < d->sx0) return 1;
    return d->sy1 < 1024;
}

void state(const GsState *d) {
    now = *d;
    Command &k = base;
    k = Command();
    fresh = true;
    never = (d->zte && d->ztst == 0) || d->sy1 < d->sy0 || d->sx1 < d->sx0;
    if (never) return;

    k.colour = index_of(*target_for(d->fbp, d->fbw, d->fpsm, false, d->sy1 + 1));
    k.depth = -1;
    if (d->zte && !(d->ztst == 1 && d->zmsk)) {
        k.depth = index_of(*target_for(d->zbp, d->fbw, d->zpsm, true, targets[k.colour].h));
        k.write_z = !d->zmsk;
        k.zfunc = d->ztst == 1 ? GL_ALWAYS : d->ztst == 2 ? GL_GEQUAL : GL_GREATER;
    }
    k.wide = wide;
    see();

    k.picture = -1;
    auto set = [&](int i, int a, int b, int c, int e) { k.u[i][0] = a; k.u[i][1] = b; k.u[i][2] = c; k.u[i][3] = e; };
    if (d->tme && d->target) {
        k.picture = index_of(*find(d->tbp, d->tbw, d->tpsm, false));
        targets[k.picture].last_use = ++use_count;
    } else if (d->tme) {
        TexImage *t = d->image;
        if (!t->gpu) {
            gl.ActiveTexture(GL_TEXTURE0);
            t->gpu = new_texture(GL_RGBA8UI, static_cast<int>(t->w), static_cast<int>(t->h), GL_RGBA_INTEGER, GL_UNSIGNED_BYTE, t->texels);
            stats.textures++;
        }
        k.image = t->gpu;
    }
    const int kind = is16(d->fpsm) ? 2 : is24(d->fpsm) ? 1 : 0;
    if (d->tme) {
        set(0, d->target ? 2 : 1, d->fst, d->tfx, d->tcc);
        set(2, static_cast<int>(d->tw), static_cast<int>(d->th), static_cast<int>(d->wms), static_cast<int>(d->wmt));
        set(3, static_cast<int>(d->minu), static_cast<int>(d->maxu), static_cast<int>(d->minv), static_cast<int>(d->maxv));
        if (d->target)
            set(8, static_cast<int>(d->texa & 255), static_cast<int>(d->texa >> 32 & 255), static_cast<int>(d->texa >> 15 & 1),
                is16(d->tpsm) ? 2 : is24(d->tpsm) ? 1 : 0);
    }
    set(4, static_cast<int>(d->fogcol & 255), static_cast<int>(d->fogcol >> 8 & 255), static_cast<int>(d->fogcol >> 16 & 255), d->clamp);

    // blending: (A - B) * C + D; 0 the source, 1 the destination, 2 nothing (3 too)
    const int A = std::min(static_cast<int>(d->alpha & 3), 2), B = std::min(static_cast<int>(d->alpha >> 2 & 3), 2);
    const int C = std::min(static_cast<int>(d->alpha >> 4 & 3), 2), D = std::min(static_cast<int>(d->alpha >> 6 & 3), 2);
    const uint32_t mask = d->fbmsk == 1 ? 0 : d->fbmsk;
    k.feedback = d->date || odd_mask(mask, d->fpsm);
    if (d->abe) {
        const bool uses_dst_alpha = C == 1 && A != B;
        const int ks = (A == 0) - (B == 0), kd = (A == 1) - (B == 1);
        const bool minus_src = ks < 0 && D != 0, minus_dst = kd < 0 && D != 1;
        // (16 bits: the card would keep the bits memory hasn't; whole steps are the same either way)
        if (is16(d->fpsm) && !(C == 2 && d->fix == 0x80)) k.feedback = 1;
        if (uses_dst_alpha || d->pabe || !d->clamp || (minus_src && (minus_dst || d->fbmsk == 1))) k.feedback = 1;
        k.blend = !k.feedback;
        k.equation = minus_src ? 2 : minus_dst ? 1 : 0;
    }
    // tests: no blending by the card, but as the GS does it (1) or as an ideal card would (2)
    static const char *const how = getenv("OUTBREAK_GPU_EXACT");
    const bool ideal = how && *how == '2' && !k.feedback;
    if (how && !ideal) {
        k.feedback = 1;
        k.blend = 0;
    }
    set(1, d->linear, d->fge, scale, d->abe);
    set(5, d->ate ? d->atst : 1, d->aref, k.feedback, d->fba);
    set(6, A, B, C, D);
    set(7, d->fix, static_cast<int>(d->fbmsk), d->date ? 1 + d->datm : 0, d->pabe);
    k.halved = d->fbmsk == 1 && !is16(d->fpsm);
    set(9, kind, k.halved, k.equation == 2, d->tme && !d->target && !d->linear && (d->tpsm == PSMCT32 || d->tpsm == PSMCT24) ? 1 + fine : 0);
    if (ideal) {
        k.u[5][2] = 2;
        k.feedback = 1;
        k.blend = 0;
    }
    const uint32_t rgb = is16(d->fpsm) ? 0xF8F8F8 : 0xFFFFFF;
    k.write_rgb = 1;
    k.write_a = kind != 1;
    if (!k.feedback) {                  // all of a channel or nothing: the three colours together, as games do
        if ((mask & rgb) == rgb) k.write_rgb = 0;
        else if ((mask & rgb) != 0) {
            k.feedback = 1;
            k.blend = 0;
            k.u[5][2] = 1;
        }
        if (mask >> 31) k.write_a = 0;
    }
}

int texture_is_target(const GsState *d) {
    const Target *t = find(d->tbp, d->tbw, d->tpsm, false);
    if (!t || t->stale || (d->tpsm != PSMCT32 && d->tpsm != PSMCT24 && d->tpsm != PSMCT16 && d->tpsm != PSMCT16S)) return 0;
    if (t->bp == d->fbp) return 0;      // it's being drawn into: through memory, one after the other
    const int me = index_of(*t);
    for (int i = 0; i < t->npages; i++)
        if (owner[t->pages[i]] != me) return 0;
    return d->wms < 2 && d->wmt < 2;
}

int pending(uint32_t page) { return owner[page & 511] >= 0; }
void need(uint32_t page) {
    const int o = owner[page & 511];
    if (o >= 0) write_back(targets[o]);
}
// The game uploads textures over the shadow buffer once a frame is done, and clears it before it draws
// shadows again: a 16-bit picture isn't worth reading back for that.
void overwrite(uint32_t page) {
    const int o = owner[page & 511];
    if (o < 0) return;
    Target &t = targets[o];
    if (t.depth || !is16(t.psm)) {
        write_back(t);
        return;
    }
    owner[page & 511] = -1;
    t.stale = true;
    unmark(t);
}
void flush() {
    submit();
    for (Target &t : targets)
        if (t.used) write_back(t);
}
void drop(TexImage *t) {
    if (t->gpu) gl.DeleteTextures(1, &t->gpu);
}

// The target the screen shows, up to date; null when the picture is only in memory.
Target *on_screen(const GsDisplay &d) {
    Target *t = find(d.bp, d.bw, d.psm == 1 ? static_cast<uint32_t>(PSMCT24) : d.psm, false);
    if (!t || d.x + d.w > t->w || d.y + d.h > t->h) return nullptr;
    if (!check(*t)) load(*t);
    whole_red(*t);
    return t;
}

}

extern "C" const GsRenderer gpu_renderer = {
    "graphics card", supports, state, triangle, sprite, line, texture_is_target, pending, need, overwrite, flush, submit, drop,
};

extern "C" int gpu_init(GpuGetProc get) {
#define F(type, name) gl.name = reinterpret_cast<type>(get("gl" #name));
    GL_FUNCTIONS(F)
#undef F
    if (!gl.GetString || !gl.GetIntegerv || !gl.GetStringi) {
        log_warn("gpu: no OpenGL functions");
        return 0;
    }
    GLint major = 0, minor = 0, n = 0;
    gl.GetIntegerv(GL_MAJOR_VERSION, &major);
    gl.GetIntegerv(GL_MINOR_VERSION, &minor);
    auto text = [](GLenum e) { const GLubyte *s = gl.GetString(e); return s ? reinterpret_cast<const char *>(s) : "?"; };
    snprintf(card, sizeof card, "%s, OpenGL %s", text(GL_RENDERER), text(GL_VERSION));
    log_info("gpu: %s (%s)", card, text(GL_VENDOR));
    bool clip_control = major * 10 + minor >= 45;
    gl.GetIntegerv(GL_NUM_EXTENSIONS, &n);
    for (GLint i = 0; i < n && !clip_control; i++) {
        const GLubyte *s = gl.GetStringi(GL_EXTENSIONS, static_cast<GLuint>(i));
        clip_control = s && !strcmp(reinterpret_cast<const char *>(s), "GL_ARB_clip_control");
    }
    if (major * 10 + minor < 33 || !clip_control) {
        log_warn("gpu: OpenGL 3.3 with ARB_clip_control is needed: a newer driver may have it");
        return 0;
    }
#define F(type, name) if (!gl.name) { log_warn("gpu: the driver has no gl" #name); return 0; }
    GL_FUNCTIONS(F)
#undef F
    gl.GetIntegerv(GL_MAX_TEXTURE_SIZE, &max_size);

    draw_prog.id = program(kDrawVs, kDrawFs);
    down.id = program(kFullVs, kDownFs);
    up.id = program(kFullVs, kUpFs);
    up_depth.id = program(kFullVs, kUpDepthFs);
    show.id = program(kFullVs, kShowFs);
    halve.id = program(kFullVs, kHalveFs);
    twice.id = program(kFullVs, kDoubleFs);
    if (!draw_prog.id || !down.id || !up.id || !up_depth.id || !show.id || !halve.id || !twice.id) return 0;
    draw_prog.u = gl.GetUniformLocation(draw_prog.id, "u");
    draw_prog.size = gl.GetUniformLocation(draw_prog.id, "size");
    draw_prog.middle = gl.GetUniformLocation(draw_prog.id, "middle");
    draw_prog.way = gl.GetUniformLocation(draw_prog.id, "way");
    down.arg = gl.GetUniformLocation(down.id, "scale");
    up.arg = gl.GetUniformLocation(up.id, "scale");
    up_depth.arg = gl.GetUniformLocation(up_depth.id, "scale");
    show.arg = gl.GetUniformLocation(show.id, "part");
    gl.UseProgram(twice.id);
    gl.Uniform1i(gl.GetUniformLocation(twice.id, "low"), 3);
    gl.UseProgram(draw_prog.id);
    gl.Uniform1i(gl.GetUniformLocation(draw_prog.id, "image"), 0);
    gl.Uniform1i(gl.GetUniformLocation(draw_prog.id, "picture"), 1);
    gl.Uniform1i(gl.GetUniformLocation(draw_prog.id, "under"), 2);
    gl.Uniform1i(gl.GetUniformLocation(draw_prog.id, "low"), 3);

    gl.GenBuffers(1, &stream);
    gl.GenVertexArrays(1, &draw_vao);
    gl.GenVertexArrays(1, &empty_vao);
    gl.BindVertexArray(draw_vao);
    gl.BindBuffer(GL_ARRAY_BUFFER, stream);
    auto at = [](size_t o) { return reinterpret_cast<const void *>(o); };
    gl.VertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), at(offsetof(Vertex, x)));
    gl.VertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(Vertex), at(offsetof(Vertex, rgba)));
    gl.VertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), at(offsetof(Vertex, s)));
    gl.VertexAttribIPointer(3, 4, GL_INT, sizeof(Vertex), at(offsetof(Vertex, uv)));
    gl.VertexAttribIPointer(4, 4, GL_SHORT, sizeof(Vertex), at(offsetof(Vertex, first)));
    gl.VertexAttribPointer(5, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), at(offsetof(Vertex, was)));
    gl.VertexAttribPointer(6, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), at(offsetof(Vertex, was) + 3 * sizeof(float)));
    for (GLuint i = 0; i < 7; i++) gl.EnableVertexAttribArray(i);
    gl.GenSamplers(1, &nearest);
    gl.GenSamplers(1, &smooth);
    for (GLuint s : {nearest, smooth}) {
        const GLint f = s == smooth ? GL_LINEAR : GL_NEAREST;
        gl.SamplerParameteri(s, GL_TEXTURE_MIN_FILTER, f);
        gl.SamplerParameteri(s, GL_TEXTURE_MAG_FILTER, f);
        gl.SamplerParameteri(s, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        gl.SamplerParameteri(s, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }
    gl.GenFramebuffers(1, &tmp_fbo);
    gl.GenQueries(kQueries, queries);
    gl.PixelStorei(GL_UNPACK_ALIGNMENT, 4);
    gl.PixelStorei(GL_PACK_ALIGNMENT, 4);
    gl.ClipControl(GL_UPPER_LEFT, GL_ZERO_TO_ONE);
    gl.Enable(GL_DEPTH_CLAMP);
    gl.Disable(GL_DITHER);
    for (int8_t &o : owner) o = -1;
    // one try at everything a frame needs
    Target *c = target_for(0, 8, PSMCT32, false, 448), *z = target_for(0x1C00, 8, PSMZ32, true, 448);
    attach(c->fbo, c->tex, z->tex);
    const GLenum status = gl.CheckFramebufferStatus(GL_FRAMEBUFFER), error = gl.GetError();
    forget(*c);
    forget(*z);
    if (status != GL_FRAMEBUFFER_COMPLETE || error != GL_NO_ERROR) {
        log_warn("gpu: setting up failed (framebuffer %x, error %x)", status, error);
        return 0;
    }
    return 1;
}

extern "C" const char *gpu_name(void) { return card; }
extern "C" void gpu_set_fine(int on) { fine = on != 0; }
extern "C" int gpu_scale(void) { return scale; }
extern "C" int gpu_max_scale(void) { return std::max(1, std::min(max_size / 1024, 8)); }

extern "C" void gpu_set_scale(int s) {
    s = std::min(std::max(s, 1), gpu_max_scale());
    if (s == scale) return;
    for (Target &t : targets) forget(t);
    scale = s;
}

extern "C" void gpu_set_between(int on) { between_wanted = on != 0; }

// Which picture this v-blank shows: a new one is preceded by the one between it and the last, if the game takes its time
// (what draws a new one each v-blank has no room for more).
extern "C" void gpu_vblank(void) {
    static unsigned last;
    static int shown_for;
    GsDisplay d;
    submit();
    show_between = nullptr;
    Target *t = gs_display_area(&d, 1024, 1024) ? on_screen(d) : nullptr;
    if (!t) return;
    if (t->serial != last) {
        if (shown_for >= 2 && t->has_between && between_wanted) show_between = t;
        last = t->serial;
        shown_for = 0;
    }
    shown_for++;
}

extern "C" void gpu_present(int w, int h, const uint32_t *pixels, int pw, int ph) {
    static uint32_t from_memory[1024 * 1024];
    submit();
    GsDisplay d;
    const bool any = pixels || gs_display_area(&d, 1024, 1024);
    Target *t = any && !pixels ? on_screen(d) : nullptr;
    if (any && !pixels && !t && gs_read_display(from_memory, &pw, &ph, 1024, 1024)) pixels = from_memory;
    if (w < 1 || h < 1) {
        end_timing();
        return;
    }
    begin_timing();
    gl.ActiveTexture(GL_TEXTURE0);
    if (pixels) {
        if (!shown_tex || shown_w != pw || shown_h != ph) {
            if (shown_tex) gl.DeleteTextures(1, &shown_tex);
            shown_tex = new_texture(GL_RGBA8, pw, ph, GL_BGRA, GL_UNSIGNED_BYTE, pixels);
            shown_w = pw;
            shown_h = ph;
        } else {
            gl.BindTexture(GL_TEXTURE_2D, shown_tex);
            gl.TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, pw, ph, GL_BGRA, GL_UNSIGNED_BYTE, pixels);
        }
    }
    gl.BindFramebuffer(GL_FRAMEBUFFER, 0);
    gl.Disable(GL_SCISSOR_TEST);
    gl.Disable(GL_BLEND);
    gl.Disable(GL_DEPTH_TEST);
    gl.ColorMask(1, 1, 1, 1);
    gl.ClearColor(0, 0, 0, 1);
    gl.Clear(GL_COLOR_BUFFER_BIT);
    if (t || pixels) {
        // a TV's 4:3, whatever the picture's size; or as much more as it was drawn for; or a film without its bars
        const GsShape shape = t ? t->shape : GsShape{GS_WHOLE, 1000};
        const bool band = shape.kind == GS_BAND && d.h == 448;
        const float form = 4.0f / 3.0f * (shape.kind == GS_WIDE ? static_cast<float>(shape.ratio) / 1000.0f : band ? 448.0f / 320.0f : 1.0f);
        const int vw = std::min(w, static_cast<int>(static_cast<float>(h) * form + 0.5f)), vh = std::min(h, static_cast<int>(static_cast<float>(w) / form + 0.5f));
        if (band) {
            d.y += 64;
            d.h = 320;
        }
        gl.ClipControl(GL_LOWER_LEFT, GL_ZERO_TO_ONE);      // a window's rows count from the bottom
        gl.Viewport((w - vw) / 2, (h - vh) / 2, vw, vh);
        gl.UseProgram(show.id);
        if (t) {
            const float tw = static_cast<float>(t->w), th = static_cast<float>(t->h);
            gl.Uniform4f(show.arg, static_cast<float>(d.x) / tw, static_cast<float>(d.y) / th, static_cast<float>(d.w) / tw, static_cast<float>(d.h) / th);
        } else {
            gl.Uniform4f(show.arg, 0, 0, 1, 1);
        }
        gl.BindSampler(0, smooth);
        gl.BindTexture(GL_TEXTURE_2D, t ? (t == show_between ? t->between : t->tex) : shown_tex);
        gl.BindVertexArray(empty_vao);
        gl.DrawArrays(GL_TRIANGLES, 0, 3);
        gl.BindTexture(GL_TEXTURE_2D, 0);
        gl.BindSampler(0, nearest);
        gl.ClipControl(GL_UPPER_LEFT, GL_ZERO_TO_ONE);
    }
    end_timing();
}

extern "C" int gpu_read_display(uint32_t *out, int *w, int *h, size_t max) {
    submit();
    GsDisplay d;
    if (!gs_display_area(&d, 1024, 1024)) return 0;
    Target *t = on_screen(d);
    if (!t) {
        if (max < 1024 * 1024) return 0;
        return gs_read_display(out, w, h, 1024, 1024);
    }
    *w = d.w * scale;
    *h = d.h * scale;
    if (static_cast<size_t>(*w) * static_cast<size_t>(*h) > max) return 0;
    attach(tmp_fbo, t == show_between ? t->between : t->tex, 0);
    gl.ReadPixels(d.x * scale, d.y * scale, *w, *h, GL_BGRA, GL_UNSIGNED_BYTE, out);
    for (int i = 0; i < *w * *h; i++) out[i] |= 0xFF000000u;
    return 1;
}

extern "C" void gpu_stats(GpuStats *s) {
    *s = stats;
    const GLenum e = gl.GetError();
    if (e != GL_NO_ERROR) log_warn("gpu: OpenGL error %x", e);
    const double ms = stats.ms;
    stats = GpuStats();
    stats.ms = ms;
}
