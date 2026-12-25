// Decoded-texture cache (see texcache.h).
//
// Two steps. A "view" is a place in GS memory read as a texture (TexKey), with the write counts of
// its pages when it was last looked at: while they stand, its texels do too. When they don't, the
// blocks it covers and its CLUT are hashed, and an "image" with that content is looked up, or
// decoded. Least recently used images go first when the cache passes its memory budget.
#include "texcache.h"
#include "gs_draw.h"

#include <emmintrin.h>

#include <cstring>
#include <list>
#include <unordered_map>
#include <vector>

uint32_t g_tc_page_gen[512];

namespace {

constexpr size_t kBudgetTexels = 32u << 20;     // 128 MiB of RGBA
constexpr uint32_t kMaxSide = 1024;

struct ViewHash {
    size_t operator()(const TexKey &k) const {
        uint32_t h = k.tbp;
        auto mix = [&h](uint32_t v) { h = (h ^ v) * 0x9E3779B1u; h ^= h >> 15; };
        mix(k.tbw); mix(k.psm); mix(k.tw); mix(k.th); mix(k.cbp); mix(k.cpsm); mix(k.csa);
        mix(static_cast<uint32_t>(k.texa)); mix(static_cast<uint32_t>(k.texa >> 32));
        return h;
    }
};
struct ViewEq {
    bool operator()(const TexKey &a, const TexKey &b) const {
        return a.tbp == b.tbp && a.tbw == b.tbw && a.psm == b.psm && a.tw == b.tw && a.th == b.th &&
               a.cbp == b.cbp && a.cpsm == b.cpsm && a.csa == b.csa && a.texa == b.texa;
    }
};

struct ImageKey {
    uint64_t lo, hi;                            // hash of the content
    uint32_t psm, tw, th;
    bool operator==(const ImageKey &o) const { return lo == o.lo && hi == o.hi && psm == o.psm && tw == o.tw && th == o.th; }
};
struct ImageHash {
    size_t operator()(const ImageKey &k) const { return static_cast<size_t>(k.lo ^ k.lo >> 32); }
};
struct Image {
    TexImage pub;
    std::vector<uint32_t> texels;
    std::list<ImageKey>::iterator lru;
};

struct View {
    std::vector<uint16_t> pages, blocks;
    std::vector<uint32_t> gens;                 // g_tc_page_gen[pages[i]] when last looked at
    ImageKey image;
    TexImage *found = nullptr;                  // the image, null when it's gone
};

std::unordered_map<TexKey, View, ViewHash, ViewEq> g_views;
std::unordered_map<ImageKey, Image, ImageHash> g_images;
std::list<ImageKey> g_lru;                      // front: most recently used
size_t g_texels;

bool is_indexed(uint32_t psm) {
    switch (psm) {
    case PSMT8: case PSMT4: case PSMT8H: case PSMT4HL: case PSMT4HH: return true;
    }
    return false;
}

// The blocks (256 bytes) a texture's texels are in, and their pages.
void find_blocks(const TexKey &k, View &v) {
    static const uint32_t bw[GS_LAYOUTS] = {8, 16, 16, 16, 32}, bh[GS_LAYOUTS] = {8, 8, 8, 16, 16};
    static const uint32_t per_block[GS_LAYOUTS] = {64, 128, 128, 256, 512};
    const int lay = gs_layout(k.psm);
    bool seen[512] = {};
    for (uint32_t y = 0; y < k.th; y += bh[lay])
        for (uint32_t x = 0; x < k.tw; x += bw[lay]) {
            int cls;
            uint32_t row = gs_row(lay, k.tbp, k.tbw, y, &cls);
            uint32_t b = ((row + gs_xtab[lay][cls][x]) / per_block[lay]) & 0x3FFF;
            v.blocks.push_back(static_cast<uint16_t>(b));
            seen[b >> 5] = true;
        }
    if (is_indexed(k.psm)) seen[(k.cbp >> 5) & 511] = seen[((k.cbp + 4) >> 5) & 511] = true;
    for (uint32_t i = 0; i < 512; i++)
        if (seen[i]) v.pages.push_back(static_cast<uint16_t>(i));
    v.gens.resize(v.pages.size());
}

struct Hasher {
    __m128i a = _mm_set_epi32(0x1F83D9AB, 0x5BE0CD19, 0x6A09E667, static_cast<int>(0xBB67AE85));
    __m128i b = _mm_set_epi32(0x3C6EF372, static_cast<int>(0xA54FF53A), 0x510E527F, static_cast<int>(0x9B05688C));
    __m128i key = _mm_set_epi32(0x165667B1, static_cast<int>(0x9E3779B1), static_cast<int>(0xC2B2AE3D), 0x27D4EB2F);

    void add(const void *data, size_t bytes) {  // a multiple of 32
        const __m128i *p = static_cast<const __m128i *>(data);
        const __m128i step = _mm_set_epi32(0x61C88647, 0x7F4A7C15, static_cast<int>(0x85EBCA77), 0x2545F491);
        for (size_t i = 0; i < bytes / 16; i += 2) {
            __m128i x = _mm_loadu_si128(p + i), y = _mm_loadu_si128(p + i + 1);
            __m128i kx = _mm_xor_si128(x, key), ky = _mm_xor_si128(y, _mm_shuffle_epi32(key, 0x4E));
            a = _mm_add_epi64(a, _mm_add_epi64(_mm_mul_epu32(kx, _mm_shuffle_epi32(kx, 0xB1)), _mm_shuffle_epi32(y, 0x4E)));
            b = _mm_add_epi64(b, _mm_add_epi64(_mm_mul_epu32(ky, _mm_shuffle_epi32(ky, 0xB1)), _mm_shuffle_epi32(x, 0x4E)));
            key = _mm_add_epi32(key, step);
        }
        __m128i t = _mm_xor_si128(a, _mm_srli_epi64(b, 29));
        a = _mm_xor_si128(b, _mm_slli_epi64(a, 7));
        b = t;
    }
    void finish(uint64_t &lo, uint64_t &hi) const {
        alignas(16) uint64_t v[4];
        _mm_store_si128(reinterpret_cast<__m128i *>(v), a);
        _mm_store_si128(reinterpret_cast<__m128i *>(v + 2), b);
        auto mix = [](uint64_t h) { h ^= h >> 33; h *= 0xFF51AFD7ED558CCDull; h ^= h >> 33; return h; };
        lo = mix(v[0] ^ mix(v[3]));
        hi = mix(v[1] + mix(v[2]) + 1);
    }
};

void make_room(size_t texels) {
    if (g_texels + texels <= kBudgetTexels) return;
    gs_ren->finish();                           // queued primitives may still sample what goes
    while (g_texels + texels > kBudgetTexels && !g_lru.empty()) {
        auto it = g_images.find(g_lru.back());
        g_texels -= it->second.texels.size();
        gs_ren->drop(&it->second.pub);
        g_images.erase(it);
        g_lru.pop_back();
    }
    for (auto &v : g_views) v.second.found = nullptr;
}

void decode(const TexKey &k, const uint32_t *clut, TexelFn texel, void *ctx, uint32_t *out) {
    const int lay = gs_layout(k.psm);
    for (uint32_t y = 0; y < k.th; y++) {
        int cls;
        const uint32_t row = gs_row(lay, k.tbp, k.tbw, y, &cls), *xt = gs_xtab[lay][cls];
        switch (k.psm) {
        case PSMT8:
            for (uint32_t x = 0; x < k.tw; x++) *out++ = clut[gs_mem.b[(row + xt[x]) & (GS_MEM_BYTES - 1)]];
            break;
        case PSMT4:
            for (uint32_t x = 0; x < k.tw; x++) {
                uint32_t a = (row + xt[x]) & (GS_MEM_BYTES * 2 - 1);
                *out++ = clut[(gs_mem.b[a >> 1] >> ((a & 1) * 4)) & 15];
            }
            break;
        case PSMT8H: case PSMT4HL: case PSMT4HH: {
            const int shift = k.psm == PSMT4HH ? 28 : 24;
            const uint32_t mask = k.psm == PSMT4HL ? 15 : 255;
            for (uint32_t x = 0; x < k.tw; x++)
                *out++ = clut[(gs_mem.w[(row + xt[x]) & (GS_MEM_BYTES / 4 - 1)] >> shift) & mask];
            break;
        }
        case PSMCT32: case PSMZ32:
            for (uint32_t x = 0; x < k.tw; x++) *out++ = gs_mem.w[(row + xt[x]) & (GS_MEM_BYTES / 4 - 1)];
            break;
        default:
            for (uint32_t x = 0; x < k.tw; x++) *out++ = texel(ctx, x, y);
            break;
        }
    }
}

}  // namespace

extern "C" TexImage *tc_get(const TexKey *key, TexClutFn clut, TexelFn texel, void *ctx) {
    if (key->tw > kMaxSide || key->th > kMaxSide) return nullptr;
    if (g_views.size() > 8192) g_views.clear();
    auto ins = g_views.try_emplace(*key);
    View &v = ins.first->second;
    bool same = !ins.second && v.found;
    if (ins.second) find_blocks(*key, v);
    for (size_t i = 0; i < v.pages.size(); i++) {
        if (gs_ren->pending(v.pages[i])) gs_ren->need(v.pages[i]);      // it's being drawn into
        uint32_t gen = g_tc_page_gen[v.pages[i]];
        if (gen != v.gens[i]) {
            same = false;
            v.gens[i] = gen;
        }
    }
    if (same) return v.found;

    Hasher h;
    for (uint16_t b : v.blocks) h.add(gs_mem.b + b * 256u, 256);
    alignas(16) uint32_t colours[256 + 8] = {};
    if (is_indexed(key->psm)) {
        uint32_t n = clut(ctx, colours);
        h.add(colours, n * 4);
    } else {
        std::memcpy(colours + 256, &key->texa, 8);
        h.add(colours + 256, 32);
    }
    ImageKey k = {};
    h.finish(k.lo, k.hi);
    k.psm = key->psm;
    k.tw = key->tw;
    k.th = key->th;
    auto it = g_images.find(k);
    if (it == g_images.end()) {
        const size_t n = static_cast<size_t>(key->tw) * key->th;
        make_room(n);
        it = g_images.try_emplace(k).first;
        it->second.texels.resize(n);
        g_texels += n;
        g_lru.push_front(k);
        it->second.lru = g_lru.begin();
        it->second.pub = {it->second.texels.data(), key->tw, key->th, 0};
        decode(*key, colours, texel, ctx, it->second.texels.data());
    } else {
        g_lru.splice(g_lru.begin(), g_lru, it->second.lru);
    }
    v.image = k;
    v.found = &it->second.pub;
    return v.found;
}

extern "C" void tc_drop_gpu(void) {
    for (auto &i : g_images) {
        gs_ren->drop(&i.second.pub);
        i.second.pub.gpu = 0;
    }
}

extern "C" void tc_reset(void) {
    tc_drop_gpu();
    g_views.clear();
    g_images.clear();
    g_lru.clear();
    g_texels = 0;
    for (uint32_t &n : g_tc_page_gen) n++;      // memory was cleared
}
