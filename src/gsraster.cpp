// The GS model's rasterizer: triangles and sprites, four pixels at a time (SSE4.1), on all
// processors.
//
// A primitive is set up once and queued; the queue is drawn when it's full or when something else
// needs the memory it draws into. Each worker takes its own rows (bands of eight), so no two touch
// the same pixel and every pixel sees the primitives in order.
#include "gs_draw.h"
#include "texcache.h"

#include <smmintrin.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <pthread.h>
#include <semaphore.h>
#include <signal.h>
#include <unistd.h>
#endif

namespace {

// --- Primitives ----------------------------------------------------------------------------------

struct Prim {
    uint32_t state;
    int32_t x0, y0, x1, y1;             // inside the scissor, x1 and y1 exclusive
    bool sprite;
    // edges: inside where a * x + b * y + c >= 0 (whole numbers, exact in a double)
    double ea[3], eb[3], ec[3];
    // values at (x0, y0) and their steps
    __m128 col, coldx, coldy;           // r g b a
    __m128 tex, texdx, texdy;           // s t q (scaled to 1/16 texels), fog
    double z, zdx, zdy;
    int32_t u, v, du, dv;               // sprites: 16.16 texels
};

std::vector<GsState> states;
uint8_t pending[512];
bool any_pending;

constexpr size_t kMaxPrims = 4096, kMaxStates = 512;

// The queue: fixed storage, since 32-bit Windows aligns allocated memory to 8 bytes only and the
// SSE values in a Prim need 16.
struct PrimQueue {
    alignas(16) unsigned char bytes[kMaxPrims * sizeof(Prim)];
    size_t n;
    Prim *begin() { return reinterpret_cast<Prim *>(bytes); }
    Prim *end() { return begin() + n; }
    size_t size() const { return n; }
    bool empty() const { return n == 0; }
    Prim &back() { return begin()[n - 1]; }
    void push_back(const Prim &p) { begin()[n++] = p; }
    void clear() { n = 0; }
};
PrimQueue prims;

// --- Pixels --------------------------------------------------------------------------------------

inline uint32_t wrap(uint32_t mode, int32_t c, uint32_t size, uint32_t min, uint32_t max) {
    switch (mode) {
    case 0: return static_cast<uint32_t>(c) & (size - 1);
    case 1: return c < 0 ? 0 : static_cast<uint32_t>(c) >= size ? size - 1 : static_cast<uint32_t>(c);
    case 2: return c < static_cast<int32_t>(min) ? min : c > static_cast<int32_t>(max) ? max : static_cast<uint32_t>(c);
    default: return (static_cast<uint32_t>(c) & min) | max;
    }
}

template <bool LINEAR> inline uint32_t sample(const GsState &d, int32_t u, int32_t v) {
    auto wu = [&](int32_t c) { return wrap(d.wms, c, d.tw, d.minu, d.maxu); };
    auto wv = [&](int32_t c) { return wrap(d.wmt, c, d.th, d.minv, d.maxv); };
    if (!LINEAR) return d.tex[wv(v >> 4) * d.tw + wu(u >> 4)];
    u -= 8;                             // a texel's centre is at .5
    v -= 8;
    uint32_t fu = static_cast<uint32_t>(u) & 15, fv = static_cast<uint32_t>(v) & 15;
    const uint32_t *r0 = d.tex + wv(v >> 4) * d.tw, *r1 = d.tex + wv((v >> 4) + 1) * d.tw;
    uint32_t c0 = wu(u >> 4), c1 = wu((u >> 4) + 1);
    uint32_t a = r0[c0], b = r0[c1], c = r1[c0], e = r1[c1];
    uint32_t wa = (16 - fu) * (16 - fv), wb = fu * (16 - fv), wc = (16 - fu) * fv, we = fu * fv;
    const uint32_t m = 0x00FF00FF;      // two channels at a time
    uint32_t rb = ((a & m) * wa + (b & m) * wb + (c & m) * wc + (e & m) * we) >> 8 & m;
    uint32_t ga = ((a >> 8 & m) * wa + (b >> 8 & m) * wb + (c >> 8 & m) * wc + (e >> 8 & m) * we) & 0xFF00FF00u;
    return rb | ga;
}

// Addresses of one row of a buffer.
struct RowAddr {
    uint32_t base, mask;
    const uint32_t *x;
    uint32_t operator[](int32_t i) const { return (base + x[i]) & mask; }
};
inline RowAddr row_addr(int layout, uint32_t bp, uint32_t bw, int32_t y) {
    int cls;
    uint32_t b = gs_row(layout, bp, bw, static_cast<uint32_t>(y), &cls);
    return {b, (layout == GS_L32 ? GS_MEM_BYTES / 4 : GS_MEM_BYTES / 2) - 1, gs_xtab[layout][0]};
}

inline uint32_t from16(uint32_t v) {
    return (v & 31) << 3 | ((v >> 5) & 31) << 11 | ((v >> 10) & 31) << 19 | ((v >> 15) & 1) << 31;
}
inline uint32_t to16(uint32_t c) {
    return (c >> 3 & 31) | (c >> 11 & 31) << 5 | (c >> 19 & 31) << 10 | (c >> 31) << 15;
}

inline __m128i select(__m128i mask, __m128i a, __m128i b) { return _mm_blendv_epi8(b, a, mask); }
inline __m128i alpha16(__m128i v) { return _mm_shufflehi_epi16(_mm_shufflelo_epi16(v, 0xFF), 0xFF); }

struct Row {
    int32_t y, xl, xr;
};

enum { TEX_NONE, TEX_SPRITE, TEX_FLAT, TEX_PERSP };

template <int TEX, bool LINEAR> void span(const GsState &d, const Prim &p, const Row &row) {
    const int flay = d.fpsm == PSMCT16 ? GS_L16 : d.fpsm == PSMCT16S ? GS_L16S : GS_L32;
    const int zlay = d.zpsm == PSMZ16 ? GS_L16 : d.zpsm == PSMZ16S ? GS_L16S : GS_L32;
    const bool f16 = flay != GS_L32, z16 = zlay != GS_L32, z24 = d.zpsm == PSMZ24;
    const RowAddr fa = row_addr(flay, d.fbp, d.fbw, row.y), za = row_addr(zlay, d.zbp, d.fbw, row.y);
    const bool ztest = d.zte && d.ztst >= 2, zwrite = d.zte && !d.zmsk;
    const bool gouraud = !p.sprite && (d.attr & 1), fog = d.fge != 0;
    const uint32_t fbmsk = d.fbmsk | (d.fpsm == PSMCT24 ? 0xFF000000u : 0);
    const __m128i sign = _mm_set1_epi32(INT32_MIN), zero = _mm_setzero_si128(), c255 = _mm_set1_epi16(255);
    const __m128i rgb_lanes = _mm_set1_epi64x(0x0000FFFFFFFFFFFFll);

    const float fy = static_cast<float>(row.y - p.y0), fx = static_cast<float>(row.xl - p.x0);
    const __m128 half = _mm_set1_ps(0.5f), ramp = _mm_setr_ps(0, 1, 2, 3);
    __m128 col = _mm_add_ps(_mm_add_ps(p.col, _mm_mul_ps(p.coldy, _mm_set1_ps(fy))), _mm_mul_ps(p.coldx, _mm_set1_ps(fx)));
    col = _mm_add_ps(col, half);
    const __m128 col1 = p.coldx, col2 = _mm_add_ps(col1, col1), col3 = _mm_add_ps(col2, col1), col4 = _mm_add_ps(col2, col2);
    __m128 t = _mm_add_ps(_mm_add_ps(p.tex, _mm_mul_ps(p.texdy, _mm_set1_ps(fy))), _mm_mul_ps(p.texdx, _mm_set1_ps(fx)));
    auto spread = [&](int k) {
        alignas(16) float a[4], b[4];
        _mm_store_ps(a, t);
        _mm_store_ps(b, p.texdx);
        return _mm_add_ps(_mm_set1_ps(a[k]), _mm_mul_ps(_mm_set1_ps(b[k]), ramp));
    };
    __m128 s4 = spread(0), t4 = spread(1), q4 = spread(2), f4 = spread(3);
    const __m128 step = _mm_mul_ps(p.texdx, _mm_set1_ps(4.0f));
    const __m128 ds = _mm_shuffle_ps(step, step, 0x00), dt = _mm_shuffle_ps(step, step, 0x55);
    const __m128 dq = _mm_shuffle_ps(step, step, 0xAA), df = _mm_shuffle_ps(step, step, 0xFF);
    int32_t uu = p.u + p.du * (row.xl - p.x0), vv = p.v + p.dv * (row.y - p.y0);

    const double zl = p.z + p.zdy * (row.y - p.y0) + p.zdx * (row.xl - p.x0);
    __m128d z01 = _mm_setr_pd(zl, zl + p.zdx), z23 = _mm_setr_pd(zl + 2 * p.zdx, zl + 3 * p.zdx);
    const __m128d dz = _mm_set1_pd(4 * p.zdx), zbias = _mm_set1_pd(2147483648.0);
    const __m128d zmax = _mm_set1_pd(4294967295.0), zmin = _mm_setzero_pd();

    __m128i flat = _mm_cvttps_epi32(col);
    flat = _mm_packs_epi32(flat, flat);
    const uint32_t fc = d.fogcol;
    const __m128i fogc = _mm_setr_epi16(fc & 255, fc >> 8 & 255, fc >> 16 & 255, 0, fc & 255, fc >> 8 & 255, fc >> 16 & 255, 0);
    const int sel_a = d.alpha & 3, sel_b = (d.alpha >> 2) & 3, sel_c = (d.alpha >> 4) & 3, sel_d = (d.alpha >> 6) & 3;
    const __m128i fix = _mm_set1_epi16(static_cast<int16_t>(d.fix)), aref = _mm_set1_epi32(d.aref);
    const bool need_dst = d.abe || d.date || f16 || fbmsk || (d.ate && d.afail == 3);

    for (int32_t x = row.xl; x < row.xr; x += 4) {
        const int32_t left = row.xr - x;
        __m128i m = _mm_cmpgt_epi32(_mm_set1_epi32(left), _mm_setr_epi32(0, 1, 2, 3));
        alignas(16) uint32_t dz4[4], zs[4];
        __m128i z = zero;
        if (d.zte) {
            auto conv = [&](__m128d v) {
                return _mm_cvttpd_epi32(_mm_sub_pd(_mm_floor_pd(_mm_min_pd(_mm_max_pd(v, zmin), zmax)), zbias));
            };
            z = _mm_unpacklo_epi64(conv(z01), conv(z23));       // biased: compares as signed
            if (ztest) {
                const int32_t n = left < 4 ? left : 4;
                dz4[0] = dz4[1] = dz4[2] = dz4[3] = 0;
                for (int32_t i = 0; i < n; i++)
                    dz4[i] = z16 ? gs_mem.h[za[x + i]] : z24 ? gs_mem.w[za[x + i]] & 0xFFFFFF : gs_mem.w[za[x + i]];
                __m128i zb = _mm_xor_si128(_mm_load_si128(reinterpret_cast<__m128i *>(dz4)), sign);
                m = d.ztst == 2 ? _mm_andnot_si128(_mm_cmpgt_epi32(zb, z), m) : _mm_and_si128(_mm_cmpgt_epi32(z, zb), m);
            }
            z = _mm_xor_si128(z, sign);
        }
        int live = _mm_movemask_ps(_mm_castsi128_ps(m));
        if (live) {
            __m128i c01, c23;
            if (gouraud) {
                c01 = _mm_packs_epi32(_mm_cvttps_epi32(col), _mm_cvttps_epi32(_mm_add_ps(col, col1)));
                c23 = _mm_packs_epi32(_mm_cvttps_epi32(_mm_add_ps(col, col2)), _mm_cvttps_epi32(_mm_add_ps(col, col3)));
                c01 = _mm_max_epi16(_mm_min_epi16(c01, c255), zero);
                c23 = _mm_max_epi16(_mm_min_epi16(c23, c255), zero);
            } else {
                c01 = c23 = flat;
            }
            if (TEX != TEX_NONE) {
                alignas(16) int32_t u4[4], v4[4];
                alignas(16) uint32_t tx[4] = {0, 0, 0, 0};
                if (TEX == TEX_SPRITE) {
                    for (int i = 0; i < 4; i++) { u4[i] = (uu + p.du * i) >> 12; v4[i] = vv >> 12; }
                } else {
                    __m128 us = s4, vs = t4;
                    if (TEX == TEX_PERSP) {
                        __m128 none = _mm_cmpeq_ps(q4, _mm_setzero_ps());
                        __m128 q = _mm_blendv_ps(q4, _mm_set1_ps(1.0f), none);
                        us = _mm_div_ps(us, q);
                        vs = _mm_div_ps(vs, q);
                    }
                    _mm_store_si128(reinterpret_cast<__m128i *>(u4), _mm_cvttps_epi32(_mm_floor_ps(us)));
                    _mm_store_si128(reinterpret_cast<__m128i *>(v4), _mm_cvttps_epi32(_mm_floor_ps(vs)));
                }
                for (int i = 0; i < 4; i++)
                    if (live >> i & 1) tx[i] = sample<LINEAR>(d, u4[i], v4[i]);
                const __m128i tex = _mm_load_si128(reinterpret_cast<__m128i *>(tx));
                auto shade = [&](__m128i c, __m128i tc) {
                    __m128i r;
                    if (d.tfx == 1) {
                        r = tc;                                         // DECAL
                    } else {
                        r = _mm_srli_epi16(_mm_mullo_epi16(tc, c), 7);  // MODULATE
                        if (d.tfx != 0) {                               // HIGHLIGHT, HIGHLIGHT2
                            __m128i a = alpha16(c), withalpha = _mm_add_epi16(r, a);
                            __m128i aa = d.tfx == 2 ? _mm_add_epi16(a, tc) : tc;
                            r = select(rgb_lanes, withalpha, aa);
                        }
                    }
                    if (!d.tcc) r = select(rgb_lanes, r, c);
                    return _mm_min_epi16(r, c255);
                };
                c01 = shade(c01, _mm_unpacklo_epi8(tex, zero));
                c23 = shade(c23, _mm_unpackhi_epi8(tex, zero));
            }
            if (fog) {
                __m128i f = _mm_cvttps_epi32(f4);
                f = _mm_min_epi16(_mm_max_epi16(_mm_packs_epi32(f, f), zero), c255);    // f0 f1 f2 f3 ...
                f = _mm_unpacklo_epi16(f, f);
                auto mist = [&](__m128i c, __m128i ff) {
                    __m128i r = _mm_srli_epi16(_mm_add_epi16(_mm_mullo_epi16(c, ff), _mm_mullo_epi16(fogc, _mm_sub_epi16(c255, ff))), 8);
                    return select(rgb_lanes, r, c);
                };
                c01 = mist(c01, _mm_unpacklo_epi32(f, f));
                c23 = mist(c23, _mm_unpackhi_epi32(f, f));
            }
            __m128i src = _mm_packus_epi16(c01, c23);

            // the destination
            alignas(16) uint32_t raw[4] = {0, 0, 0, 0};
            __m128i dst = zero;
            if (need_dst) {
                alignas(16) uint32_t dd[4] = {0, 0, 0, 0};
                for (int i = 0; i < 4; i++) {
                    if (!(live >> i & 1)) continue;
                    if (f16) {
                        raw[i] = gs_mem.h[fa[x + i]];
                        dd[i] = from16(raw[i]);
                    } else {
                        dd[i] = raw[i] = gs_mem.w[fa[x + i]];
                    }
                }
                dst = _mm_load_si128(reinterpret_cast<__m128i *>(dd));
                if (d.fpsm == PSMCT24) dst = _mm_or_si128(_mm_and_si128(dst, _mm_set1_epi32(0xFFFFFF)), sign);
                if (d.date) {
                    __m128i one = _mm_srai_epi32(dst, 31);
                    m = d.datm ? _mm_and_si128(m, one) : _mm_andnot_si128(one, m);
                }
            }

            // the alpha test: which pixels write what
            __m128i mc = m, mz = m, keep_a = zero;
            if (d.ate && d.atst != 1) {
                __m128i a = _mm_srli_epi32(src, 24), pass;
                switch (d.atst) {
                case 0: pass = zero; break;
                case 2: pass = _mm_cmplt_epi32(a, aref); break;
                case 3: pass = _mm_andnot_si128(_mm_cmpgt_epi32(a, aref), _mm_set1_epi32(-1)); break;
                case 4: pass = _mm_cmpeq_epi32(a, aref); break;
                case 5: pass = _mm_andnot_si128(_mm_cmplt_epi32(a, aref), _mm_set1_epi32(-1)); break;
                case 6: pass = _mm_cmpgt_epi32(a, aref); break;
                default: pass = _mm_andnot_si128(_mm_cmpeq_epi32(a, aref), _mm_set1_epi32(-1)); break;
                }
                __m128i ok = _mm_and_si128(m, pass);
                switch (d.afail) {
                case 0: mc = mz = ok; break;                    // KEEP
                case 1: mz = ok; break;                         // FB_ONLY
                case 2: mc = ok; break;                         // ZB_ONLY
                default: mz = ok; keep_a = _mm_andnot_si128(pass, _mm_set1_epi32(static_cast<int>(0xFF000000u))); break;
                }
            }

            int wc = _mm_movemask_ps(_mm_castsi128_ps(mc));
            if (wc) {
                if (d.abe) {
                    auto blend = [&](__m128i cs, __m128i cd) {
                        __m128i a = sel_a == 0 ? cs : sel_a == 1 ? cd : zero, b = sel_b == 0 ? cs : sel_b == 1 ? cd : zero;
                        __m128i dd = sel_d == 0 ? cs : sel_d == 1 ? cd : zero;
                        __m128i f = sel_c == 0 ? alpha16(cs) : sel_c == 1 ? alpha16(cd) : fix;
                        // ((a - b) * f) >> 7
                        __m128i r = _mm_mulhi_epi16(_mm_slli_epi16(_mm_sub_epi16(a, b), 6), _mm_slli_epi16(f, 3));
                        r = _mm_add_epi16(r, dd);
                        return d.clamp ? _mm_max_epi16(_mm_min_epi16(r, c255), zero) : _mm_and_si128(r, c255);
                    };
                    __m128i r = _mm_packus_epi16(blend(_mm_unpacklo_epi8(src, zero), _mm_unpacklo_epi8(dst, zero)),
                                                 blend(_mm_unpackhi_epi8(src, zero), _mm_unpackhi_epi8(dst, zero)));
                    __m128i rgb = _mm_set1_epi32(0xFFFFFF);
                    if (d.pabe) rgb = _mm_and_si128(rgb, _mm_srai_epi32(src, 31));
                    src = _mm_or_si128(_mm_and_si128(rgb, r), _mm_andnot_si128(rgb, src));
                }
                if (d.fba) src = _mm_or_si128(src, sign);
                alignas(16) uint32_t out[4];
                if (f16) {
                    alignas(16) uint32_t ka[4];
                    _mm_store_si128(reinterpret_cast<__m128i *>(out), src);
                    _mm_store_si128(reinterpret_cast<__m128i *>(ka), keep_a);
                    for (int i = 0; i < 4; i++) {
                        if (!(wc >> i & 1)) continue;
                        uint32_t k = fbmsk | ka[i];
                        uint32_t k16 = (k & 0xF8 ? 31 : 0) | (k & 0xF800 ? 31 << 5 : 0) | (k & 0xF80000 ? 31 << 10 : 0) |
                                       (k & 0x80000000u ? 0x8000 : 0);
                        gs_mem.h[fa[x + i]] = static_cast<uint16_t>((raw[i] & k16) | (to16(out[i]) & ~k16));
                    }
                } else {
                    if (need_dst) {
                        __m128i k = _mm_or_si128(keep_a, _mm_set1_epi32(static_cast<int>(fbmsk)));
                        src = _mm_or_si128(_mm_and_si128(k, _mm_load_si128(reinterpret_cast<__m128i *>(raw))), _mm_andnot_si128(k, src));
                    }
                    _mm_store_si128(reinterpret_cast<__m128i *>(out), src);
                    for (int i = 0; i < 4; i++)
                        if (wc >> i & 1) gs_mem.w[fa[x + i]] = out[i];
                }
            }
            if (zwrite) {
                int wz = _mm_movemask_ps(_mm_castsi128_ps(mz));
                _mm_store_si128(reinterpret_cast<__m128i *>(zs), z);
                for (int i = 0; i < 4; i++) {
                    if (!(wz >> i & 1)) continue;
                    uint32_t a = za[x + i];
                    if (z16) gs_mem.h[a] = static_cast<uint16_t>(zs[i]);
                    else if (z24) gs_mem.w[a] = (gs_mem.w[a] & 0xFF000000u) | (zs[i] & 0xFFFFFF);
                    else gs_mem.w[a] = zs[i];
                }
            }
        }
        if (gouraud) col = _mm_add_ps(col, col4);
        if (d.zte) {
            z01 = _mm_add_pd(z01, dz);
            z23 = _mm_add_pd(z23, dz);
        }
        if (TEX == TEX_SPRITE) uu += p.du * 4;
        else if (TEX != TEX_NONE) {
            s4 = _mm_add_ps(s4, ds);
            t4 = _mm_add_ps(t4, dt);
            q4 = _mm_add_ps(q4, dq);
        }
        if (fog) f4 = _mm_add_ps(f4, df);
    }
}

using SpanFn = void (*)(const GsState &, const Prim &, const Row &);

SpanFn span_for(const GsState &d, bool sprite) {
    if (!d.tme) return span<TEX_NONE, false>;
    if (sprite) return d.linear ? span<TEX_SPRITE, true> : span<TEX_SPRITE, false>;
    if (d.fst) return d.linear ? span<TEX_FLAT, true> : span<TEX_FLAT, false>;
    return d.linear ? span<TEX_PERSP, true> : span<TEX_PERSP, false>;
}

// --- Rows and workers ----------------------------------------------------------------------------

constexpr int kBand = 3;                // rows per band: 1 << kBand

void draw_prim(const Prim &p, unsigned id, unsigned workers) {
    const GsState &d = states[p.state];
    if (d.zte && d.ztst == 0) return;
    const SpanFn fn = span_for(d, p.sprite);
    for (int32_t y = p.y0; y < p.y1; y++) {
        if (workers > 1) {
            unsigned band = static_cast<unsigned>(y) >> kBand;
            if (band % workers != id) {
                y |= (1 << kBand) - 1;                  // to the end of this band
                continue;
            }
        }
        Row r = {y, p.x0, p.x1};
        if (!p.sprite) {
            for (int i = 0; i < 3; i++) {
                double e = p.eb[i] * y + p.ec[i], a = p.ea[i];
                if (a > 0) {
                    double x = std::max(-e / a, static_cast<double>(r.xl));
                    r.xl = _mm_cvttsd_si32(_mm_ceil_sd(_mm_setzero_pd(), _mm_set_sd(std::min(x, 1e6))));
                } else if (a < 0) {
                    double x = std::min(e / -a, static_cast<double>(r.xr - 1));
                    r.xr = _mm_cvttsd_si32(_mm_floor_sd(_mm_setzero_pd(), _mm_set_sd(std::max(x, -1e6)))) + 1;
                } else if (e < 0) {
                    r.xr = r.xl;
                }
            }
        }
        if (r.xl < r.xr) fn(d, p, r);
    }
}

void draw_all(unsigned id, unsigned workers) {
    for (const Prim &p : prims) draw_prim(p, id, workers);
}

unsigned worker_count;                  // the caller is worker 0

#ifdef _WIN32
HANDLE go[16], done;
void wait_sem(HANDLE h) { WaitForSingleObject(h, INFINITE); }
void post_sem(HANDLE h) { ReleaseSemaphore(h, 1, nullptr); }
DWORD WINAPI worker(LPVOID arg) {
    unsigned id = static_cast<unsigned>(reinterpret_cast<uintptr_t>(arg));
#else
sem_t go[16], done;
void wait_sem(sem_t &s) { while (sem_wait(&s) != 0) {} }
void post_sem(sem_t &s) { sem_post(&s); }
void *worker(void *arg) {
    unsigned id = static_cast<unsigned>(reinterpret_cast<uintptr_t>(arg));
#endif
    for (;;) {
        wait_sem(go[id]);
        draw_all(id, worker_count);
        post_sem(done);
    }
    return 0;
}

void start_workers() {
    const char *e = getenv("OUTBREAK_GS_THREADS");
    long n;
#ifdef _WIN32
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    n = static_cast<long>(si.dwNumberOfProcessors);
#else
    n = sysconf(_SC_NPROCESSORS_ONLN);
#endif
    if (e) n = atol(e);
    else if (n > 8) n = 8;
    worker_count = static_cast<unsigned>(std::min(std::max(n, 1l), 16l));
#ifdef _WIN32
    done = CreateSemaphoreA(nullptr, 0, 64, nullptr);
    for (unsigned i = 1; i < worker_count; i++) {
        go[i] = CreateSemaphoreA(nullptr, 0, 64, nullptr);
        CloseHandle(CreateThread(nullptr, 256 * 1024, worker, reinterpret_cast<LPVOID>(static_cast<uintptr_t>(i)), 0, nullptr));
    }
#else
    sem_init(&done, 0, 0);
    sigset_t all, old;                  // signals are the main thread's business
    sigfillset(&all);
    pthread_sigmask(SIG_SETMASK, &all, &old);
    for (unsigned i = 1; i < worker_count; i++) {
        pthread_t t;
        sem_init(&go[i], 0, 0);
        pthread_create(&t, nullptr, worker, reinterpret_cast<void *>(static_cast<uintptr_t>(i)));
        pthread_detach(t);
    }
    pthread_sigmask(SIG_SETMASK, &old, nullptr);
#endif
}

// --- Setting up ----------------------------------------------------------------------------------

// The pages a primitive draws into: written (decoded textures there are stale) and pending.
void mark(uint32_t bp, uint32_t bw, uint32_t psm, const Prim &p) {
    const bool h16 = psm == PSMCT16 || psm == PSMCT16S || psm == PSMZ16 || psm == PSMZ16S;
    const int ys = h16 ? 6 : 5;
    for (int32_t y = p.y0 >> ys; y <= (p.y1 - 1) >> ys; y++)
        for (int32_t x = p.x0 >> 6; x <= (p.x1 - 1) >> 6; x++) {
            uint32_t page = (bp / 32 + static_cast<uint32_t>(y) * bw + static_cast<uint32_t>(x)) & 511;
            g_tc_page_gen[page]++;
            pending[page] = 1;
        }
}

void submit(Prim &p) {
    const GsState &d = states.back();
    p.state = static_cast<uint32_t>(states.size() - 1);
    mark(d.fbp, d.fbw, d.fpsm, p);
    if (d.zte && !d.zmsk) mark(d.zbp, d.fbw, d.zpsm, p);
    any_pending = true;
    prims.push_back(p);
    if (prims.size() >= kMaxPrims) {
        GsState keep = d;             // the primitives that follow still use it
        gsr_flush();
        states.push_back(keep);
    }
}

}

extern "C" int gsr_supports(const GsState *d) {
    switch (d->fpsm) {
    case PSMCT32: case PSMCT24: case PSMCT16: case PSMCT16S: break;
    default: return 0;
    }
    switch (d->zpsm) {
    case PSMZ32: case PSMZ24: case PSMZ16: case PSMZ16S: break;
    default: if (d->zte) return 0;
    }
    if (!d->tme) return 1;
    if (!d->tex) return 0;
    // a region that reaches outside the texture reads GS memory beyond it
    if (d->wms == 2 && (d->maxu >= d->tw || d->minu >= d->tw)) return 0;
    if (d->wmt == 2 && (d->maxv >= d->th || d->minv >= d->th)) return 0;
    if (d->wms == 3 && (d->minu | d->maxu) >= d->tw) return 0;
    if (d->wmt == 3 && (d->minv | d->maxv) >= d->th) return 0;
    return 1;
}

extern "C" void gsr_state(const GsState *d) {
    if (states.size() >= kMaxStates) gsr_flush();
    if (!states.empty() && (prims.empty() || prims.back().state != states.size() - 1)) states.back() = *d;
    else states.push_back(*d);
}

extern "C" int gsr_pending(uint32_t page) { return pending[page & 511]; }

extern "C" void gsr_flush(void) {
    if (any_pending) {
        if (worker_count == 0) start_workers();
        // a few small primitives aren't worth waking the others for
        long area = 0;
        for (const Prim &p : prims) {
            area += static_cast<long>(p.x1 - p.x0) * (p.y1 - p.y0);
            if (area > 8192) break;
        }
        if (worker_count == 1 || area <= 8192) {
            draw_all(0, 1);
        } else {
            for (unsigned i = 1; i < worker_count; i++) post_sem(go[i]);
            draw_all(0, worker_count);
            for (unsigned i = 1; i < worker_count; i++) wait_sem(done);
        }
        memset(pending, 0, sizeof pending);
        any_pending = false;
    }
    prims.clear();
    states.clear();
}

extern "C" void gsr_triangle(const GsVertex *a, const GsVertex *b, const GsVertex *c) {
    const GsState &d = states.back();
    const GsVertex *v[3] = {a, b, c};
    const bool gouraud = d.attr & 1;
    double X[3], Y[3];
    for (int i = 0; i < 3; i++) {
        X[i] = v[i]->x - d.ofx;
        Y[i] = v[i]->y - d.ofy;
    }
    double area = (X[1] - X[0]) * (Y[2] - Y[0]) - (X[2] - X[0]) * (Y[1] - Y[0]);
    if (area == 0) return;
    Prim p;
    p.sprite = false;
    auto up = [](double t) { return static_cast<int32_t>(std::ceil(t / 16.0)); };
    p.x0 = std::max(up(std::min({X[0], X[1], X[2]})), d.sx0);
    p.y0 = std::max(up(std::min({Y[0], Y[1], Y[2]})), d.sy0);
    p.x1 = std::min(static_cast<int32_t>(std::floor(std::max({X[0], X[1], X[2]}) / 16.0)), d.sx1) + 1;
    p.y1 = std::min(static_cast<int32_t>(std::floor(std::max({Y[0], Y[1], Y[2]}) / 16.0)), d.sy1) + 1;
    if (p.x0 >= p.x1 || p.y0 >= p.y1) return;
    const double s = area > 0 ? 1 : -1;
    for (int i = 0; i < 3; i++) {
        int j = (i + 1) % 3;
        double dx = (X[j] - X[i]) * s, dy = (Y[j] - Y[i]) * s;
        // left edges and flat top ones belong to the triangle, right and bottom ones don't
        double bias = (dy < 0 || (dy == 0 && dx > 0)) ? 0 : 1;
        p.ea[i] = -dy * 16;
        p.eb[i] = dx * 16;
        p.ec[i] = dy * X[i] - dx * Y[i] - bias;
    }
    // planes: value = v0 + gx * (x - X0) + gy * (y - Y0), in pixels
    const double k = 16.0 / area, x10 = X[1] - X[0], y10 = Y[1] - Y[0], x20 = X[2] - X[0], y20 = Y[2] - Y[0];
    const double ox = p.x0 - X[0] / 16.0, oy = p.y0 - Y[0] / 16.0;
    auto plane = [&](double f0, double f1, double f2, double &at, double &gx, double &gy) {
        double d1 = f1 - f0, d2 = f2 - f0;
        gx = (d1 * y20 - d2 * y10) * k;
        gy = (d2 * x10 - d1 * x20) * k;
        at = f0 + gx * ox + gy * oy;
    };
    alignas(16) float at[4], gx[4], gy[4];
    double q0, q1, q2;
    if (gouraud) {
        const uint8_t *r[3] = {&v[0]->r, &v[1]->r, &v[2]->r};
        for (int i = 0; i < 4; i++) {
            plane(r[0][i], r[1][i], r[2][i], q0, q1, q2);
            at[i] = static_cast<float>(q0); gx[i] = static_cast<float>(q1); gy[i] = static_cast<float>(q2);
        }
        p.col = _mm_load_ps(at); p.coldx = _mm_load_ps(gx); p.coldy = _mm_load_ps(gy);
    } else {
        p.col = _mm_setr_ps(c->r, c->g, c->b, c->a);
        p.coldx = p.coldy = _mm_setzero_ps();
    }
    if (d.tme || d.fge) {
        double t[4][3] = {};
        for (int i = 0; i < 3; i++) {
            if (d.fst) {
                t[0][i] = v[i]->u;
                t[1][i] = v[i]->v;
                t[2][i] = 1;
            } else {
                t[0][i] = static_cast<double>(v[i]->s) * d.tw * 16;
                t[1][i] = static_cast<double>(v[i]->t) * d.th * 16;
                t[2][i] = v[i]->q;
            }
            t[3][i] = v[i]->f;
        }
        for (int i = 0; i < 4; i++) {
            plane(t[i][0], t[i][1], t[i][2], q0, q1, q2);
            at[i] = static_cast<float>(q0); gx[i] = static_cast<float>(q1); gy[i] = static_cast<float>(q2);
        }
        p.tex = _mm_load_ps(at); p.texdx = _mm_load_ps(gx); p.texdy = _mm_load_ps(gy);
    } else {
        p.tex = p.texdx = p.texdy = _mm_setzero_ps();
    }
    plane(v[0]->z, v[1]->z, v[2]->z, p.z, p.zdx, p.zdy);
    p.u = p.v = p.du = p.dv = 0;
    submit(p);
}

extern "C" void gsr_sprite(const GsVertex *v0, const GsVertex *v1) {
    const GsState &d = states.back();
    int32_t X0 = v0->x - d.ofx, Y0 = v0->y - d.ofy, X1 = v1->x - d.ofx, Y1 = v1->y - d.ofy;
    if (X1 == X0 || Y1 == Y0) return;
    float u0, t0, u1, t1;
    if (d.fst) {
        u0 = static_cast<float>(v0->u) / 16.0f; t0 = static_cast<float>(v0->v) / 16.0f;
        u1 = static_cast<float>(v1->u) / 16.0f; t1 = static_cast<float>(v1->v) / 16.0f;
    } else {                            // sprites take Q from the second vertex
        float w = static_cast<float>(d.tw) / v1->q, h = static_cast<float>(d.th) / v1->q;
        u0 = v0->s * w; t0 = v0->t * h; u1 = v1->s * w; t1 = v1->t * h;
    }
    if (X0 > X1) { std::swap(X0, X1); std::swap(u0, u1); }
    if (Y0 > Y1) { std::swap(Y0, Y1); std::swap(t0, t1); }
    Prim p;
    p.sprite = true;
    p.x0 = (X0 + 15) >> 4; p.x1 = (X1 + 15) >> 4; p.y0 = (Y0 + 15) >> 4; p.y1 = (Y1 + 15) >> 4;
    float du = (u1 - u0) / static_cast<float>(X1 - X0) * 16.0f, dv = (t1 - t0) / static_cast<float>(Y1 - Y0) * 16.0f;
    float ub = u0 + du * (static_cast<float>(p.x0 * 16 - X0) / 16.0f), vb = t0 + dv * (static_cast<float>(p.y0 * 16 - Y0) / 16.0f);
    if (p.x0 < d.sx0) { ub += du * static_cast<float>(d.sx0 - p.x0); p.x0 = d.sx0; }
    if (p.y0 < d.sy0) { vb += dv * static_cast<float>(d.sy0 - p.y0); p.y0 = d.sy0; }
    p.x1 = std::min(p.x1, d.sx1 + 1);
    p.y1 = std::min(p.y1, d.sy1 + 1);
    if (p.x0 >= p.x1 || p.y0 >= p.y1) return;
    if (d.tme) {
        p.du = static_cast<int32_t>(du * 65536.0f); p.dv = static_cast<int32_t>(dv * 65536.0f);
        p.u = static_cast<int32_t>(ub * 65536.0f); p.v = static_cast<int32_t>(vb * 65536.0f);
    } else {
        p.u = p.v = p.du = p.dv = 0;
    }
    for (int i = 0; i < 3; i++) p.ea[i] = p.eb[i] = p.ec[i] = 0;
    p.col = _mm_setr_ps(v1->r, v1->g, v1->b, v1->a);
    p.coldx = p.coldy = p.texdx = p.texdy = _mm_setzero_ps();
    p.tex = _mm_setr_ps(0, 0, 1, v1->f);
    p.z = v1->z;
    p.zdx = p.zdy = 0;
    submit(p);
}

namespace {
void need_page(uint32_t) { gsr_flush(); }
void drop_nothing(TexImage *) {}
}
extern "C" const GsRenderer gsr_software = {
    "software", gsr_supports, gsr_state, gsr_triangle, gsr_sprite, nullptr, nullptr,
    gsr_pending, need_page, need_page, gsr_flush, gsr_flush, drop_nothing,
};
