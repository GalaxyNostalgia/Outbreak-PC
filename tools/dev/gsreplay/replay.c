/* gsreplay: draws a capture (gs_capture in src/gs.c: what reached the GS model during some v-blanks) again,
 * with either renderer, always the same: for comparing the two and for measuring them.
 *
 *   gsreplay [--gpu] [--scale N] [--out PREFIX] [--loops N] FILE...
 *       --out: PREFIX<file>_000.ppm ..., the picture at each v-blank, at the original's size (--big: as it was drawn)
 *       --frames: with --out, the game's two frames at the end instead (the one just drawn isn't on screen yet)
 *       --cmp: draws with both renderers and prints how far apart the pictures are
 *       --cmp --each: every picture that came on screen, not the two frames at the end
 *   OUTBREAK_TRACE_GS=from-to (v-blanks of the capture) as in the game
 */
#include "gs.h"
#include "log.h"
#include "gpu.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

int pc_skip_draw;
int vu1_cut(void) { return 1; }
uint32_t pc_vblank_count;
static uint64_t priv[0x400];
uint64_t gs_priv_reg(uint32_t offset) { return priv[(offset & 0x1FFF) / 8]; }
void gs_priv_reg_set(uint32_t offset, uint64_t v) { priv[(offset & 0x1FFF) / 8] = v; }

static double now(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + (double)t.tv_nsec * 1e-9;
}

static uint32_t pixels[8192 * 4096], other[1024 * 1024];
static int shape_given;                   /* --shape KIND: the captures' own is left alone (gs.h) */
static int use_gpu, big, cmp, frames, each, loops = 1;
static uint32_t *kept[4096];             /* --each: the software renderer's pictures */
static void compare(const char *name, int w, int h);
static const char *out;

static void write_ppm(const char *path, const uint32_t *p, int w, int h) {
    FILE *f = fopen(path, "wb");
    if (!f) return;
    fprintf(f, "P6\n%d %d\n255\n", w, h);
    for (int i = 0; i < w * h; i++) {
        uint8_t c[3] = {(uint8_t)(p[i] >> 16), (uint8_t)(p[i] >> 8), (uint8_t)p[i]};
        fwrite(c, 1, 3, f);
    }
    fclose(f);
}

/* One capture from its start; what: 0 only draw, 1 write the pictures, 2 leave the game's two
   frames in pixels, one above the other (the one being drawn isn't on screen yet). */
static int play(const uint8_t *data, size_t n, const char *name, int what, int *w, int *h) {
    int vb = 0;
    *w = *h = 0;
    for (size_t at = 0; at + 8 <= n;) {
        uint32_t kind, bytes;
        memcpy(&kind, data + at, 4);
        memcpy(&bytes, data + at + 4, 4);
        const uint8_t *p = data + at + 8;
        at += 8 + bytes;
        switch (kind) {
        case 'M': gs_load_memory(p); break;
        case 'R': gs_write_registers((const uint64_t *)(const void *)p, bytes / 16); break;
        case 'S': if (!shape_given) gs_set_shape(((const int32_t *)(const void *)p)[0], ((const int32_t *)(const void *)p)[1]); break;
        case 'G': gs_gif_write(p, bytes / 16); break;
        case 'P': gs_gif_packet(p); break;
        case 'I': gs_image_data(p, bytes); break;
        case 'V': {
            static const uint32_t regs[5] = {0x00, 0x70, 0x80, 0x90, 0xA0};
            for (int i = 0; i < 5; i++) memcpy(&priv[regs[i] / 8], p + i * 8, 8);
            if (what == 3 && vb < 4096 && gs_read_display(pixels, w, h, 1024, 1024)) {
                size_t size = (size_t)*w * (size_t)*h * 4;
                if (!use_gpu) {
                    kept[vb] = realloc(kept[vb], size);
                    memcpy(kept[vb], pixels, size);
                } else if (vb & 1) {            /* the game draws every second one */
                    char id[240];
                    snprintf(id, sizeof id, "%s@%d", name, vb);
                    memcpy(other, kept[vb], size);
                    compare(id, *w, *h);
                }
            } else if (what == 1 && !frames) {
                int ok = big && use_gpu ? gpu_read_display(pixels, w, h, sizeof pixels / 4) : gs_read_display(pixels, w, h, 1024, 1024);
                if (ok) {
                    char path[600];
                    snprintf(path, sizeof path, "%s%s_%03d.ppm", out, name, vb);
                    write_ppm(path, pixels, *w, *h);
                }
            } else if (use_gpu) {
                gpu_present(0, 0, NULL, 0, 0);
            } else {
                gs_ren->flush();
            }
            vb++;
            pc_vblank_count = (uint32_t)vb;
            break;
        }
        }
    }
    if (what == 2) {
        priv[0] = 1;
        priv[0x80 / 8] = 3ull << 23 | 2047ull << 32 | 447ull << 44;
        for (uint64_t i = 0; i < 2; i++) {
            priv[0x70 / 8] = i * 112 | 8ull << 9;
            gs_read_display(pixels + i * 512 * 448, w, h, 512, 448);
        }
        *h = 896;
    }
    if (what == 1 && frames) {
        priv[0] = 1;
        priv[0x80 / 8] = 3ull << 23 | 2047ull << 32 | 447ull << 44;
        for (uint64_t i = 0; i < 2; i++) {
            char path[600];
            priv[0x70 / 8] = i * 112 | 8ull << 9;
            if (big && use_gpu) gpu_read_display(pixels, w, h, sizeof pixels / 4);
            else gs_read_display(pixels, w, h, 512, 448);
            snprintf(path, sizeof path, "%s%s_%c.ppm", out, name, 'a' + (int)i);
            write_ppm(path, pixels, *w, *h);
        }
    }
    return vb;
}

static void compare(const char *name, int w, int h) {
    int most = 0, over[5] = {0};
    static const int limits[5] = {0, 1, 2, 4, 16};
    double sum = 0;
    static uint32_t diff[1024 * 1024];
    for (int i = 0; i < w * h; i++) {
        int m = 0;
        for (int k = 0; k < 24; k += 8) {
            int d = abs((int)(pixels[i] >> k & 255) - (int)(other[i] >> k & 255));
            if (d > m) m = d;
        }
        sum += m;
        if (m > most) most = m;
        for (int k = 0; k < 5; k++) over[k] += m > limits[k];
        int v = m * 16 > 255 ? 255 : m * 16;
        diff[i] = (uint32_t)v * 0x10101u;
    }
    double n = w * h / 100.0;
    printf("%-22s most %3d mean %.4f  differ %6.3f%%  >1 %6.3f%%  >2 %6.3f%%  >4 %6.3f%%  >16 %6.3f%%\n", name, most, sum / (w * h), over[0] / n,
           over[1] / n, over[2] / n, over[3] / n, over[4] / n);
    if (out) {
        char path[600];
        snprintf(path, sizeof path, "%s%s_sw.ppm", out, name);
        write_ppm(path, other, w, h);
        snprintf(path, sizeof path, "%s%s_gpu.ppm", out, name);
        write_ppm(path, pixels, w, h);
        snprintf(path, sizeof path, "%s%s_diff.ppm", out, name);
        write_ppm(path, diff, w, h);
    }
}

int main(int argc, char **argv) {
    int scale = 1, files = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--out") && i + 1 < argc) out = argv[++i];
        else if (!strcmp(argv[i], "--loops") && i + 1 < argc) loops = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--scale") && i + 1 < argc) scale = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--gpu")) use_gpu = 1;
        else if (!strcmp(argv[i], "--big")) big = 1;
        else if (!strcmp(argv[i], "--shape") && i + 1 < argc) shape_given = 1, gs_set_shape(atoi(argv[++i]), 1333);
        else if (!strcmp(argv[i], "--straight")) gpu_set_fine(0);          /* movies enlarged as before the improvement */
        else if (!strcmp(argv[i], "--frames")) frames = 1;
        else if (!strcmp(argv[i], "--each")) each = 1;
        else if (!strcmp(argv[i], "--cmp")) cmp = 1;
        else argv[++files] = argv[i];
    }
    if (!files) {
        fprintf(stderr, "usage: gsreplay [--gpu | --cmp] [--scale N] [--out PREFIX] [--loops N] FILE...\n");
        return 2;
    }
    if (use_gpu || cmp) {
        if (!gl_headless_context() || !gpu_init(gl_headless_proc)) {
            log_error("no OpenGL here");
            return 1;
        }
        gpu_set_scale(scale);
    }
    gs_reset();
    if (use_gpu) gs_use_renderer(&gpu_renderer);
    for (int i = 1; i <= files; i++) {
        FILE *f = fopen(argv[i], "rb");
        if (!f) continue;
        fseek(f, 0, SEEK_END);
        size_t n = (size_t)ftell(f);
        rewind(f);
        uint8_t *data = malloc(n);
        if (!data || fread(data, 1, n, f) != n) return 2;
        fclose(f);
        char name[200];
        const char *base = strrchr(argv[i], '/');
        snprintf(name, sizeof name, "%s", base ? base + 1 : argv[i]);
        if (strrchr(name, '.')) *strrchr(name, '.') = 0;
        int w, h;
        if (cmp) {
            use_gpu = 0;
            gs_use_renderer(&gsr_software);
            play(data, n, name, each ? 3 : 2, &w, &h);
            memcpy(other, pixels, sizeof other);
            use_gpu = 1;
            gs_use_renderer(&gpu_renderer);
            play(data, n, name, each ? 3 : 2, &w, &h);
            if (!each) compare(name, w, h);
        } else {
            double t = now();
            int shown = 0;
            for (int l = 0; l < loops; l++) shown += play(data, n, name, out && l == 0, &w, &h);
            t = now() - t;
            printf("%-22s %d v-blanks, %.2f ms each\n", name, shown, t * 1000 / (shown ? shown : 1));
        }
        if (use_gpu) {
            GpuStats s;
            gpu_stats(&s);
            if (getenv("OUTBREAK_TRACE_GPU"))
                printf("    %u primitives, %u draws, %u textures, %u readbacks, %u loads, %u copies, %.2f ms on the card\n", s.primitives, s.draws,
                       s.textures, s.readbacks, s.loads, s.copies, s.ms);
        }
        free(data);
    }
    return 0;
}
