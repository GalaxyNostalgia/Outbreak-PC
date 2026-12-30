/* The window: what the GS shows, sixty times a second, and the choice of what draws it. The graphics
 * card's renderer (gpu.cpp) puts its pictures there itself; if it can't start, or isn't wanted, the
 * software renderer's go through SDL. While the game runs: F9 changes the renderer, F10 the resolution
 * (the window's or the original's), F11 full screen, F12 keeps what is being drawn in a file; F1 opens the
 * options window (options.cpp), and the game waits until it is closed. */
#include "display.h"
#include "remote.h"
#include "gpu.h"
#include "gs.h"
#include "improve.h"
#include "audio.h"
#include "log.h"
#include "options.h"
#include "lobby.h"
#include "thirdperson.h"
#include "settings.h"
#include "vif1.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef HAVE_SDL2
#define SDL_MAIN_HANDLED
#include <SDL.h>
static SDL_Window *g_win;
static SDL_Renderer *g_ren;             /* without OpenGL */
static SDL_Texture *g_tex;
static SDL_GLContext g_gl;
static uint64_t g_next_tick;
#endif

#ifdef _WIN32
/* laptops with two graphics cards: the fast one, please */
__declspec(dllexport) unsigned long NvOptimusEnablement = 1;
__declspec(dllexport) unsigned long AmdPowerXpressRequestHighPerformance = 1;
#endif

#define MAX_W 1024
#define MAX_H 1024
static uint32_t g_pixels[MAX_W * MAX_H];
static int g_headless = 1, g_frame, g_dumped, g_stop;
static const char *g_dump_dir;
static uint32_t g_last_hash;
static int g_want_gpu = -1;             /* -1: not said: with a window */
static int g_resolution = -1;           /* -1: not said;  the original's times this; 0: by the window's size */
static int g_fast;                      /* tests: no waiting for the next v-blank */

int display_option(const char *name, const char *value) {
    if (!strcmp(name, "--renderer")) {
        if (!strcmp(value, "gpu")) g_want_gpu = 1;
        else if (!strcmp(value, "software")) g_want_gpu = 0;
        else return 0;
    } else if (!strcmp(name, "--resolution")) {
        if (!strcmp(value, "window")) g_resolution = 0;
        else if (!strcmp(value, "original")) g_resolution = 1;
        else if (atoi(value) > 0) g_resolution = atoi(value);
        else return 0;
    } else {
        return 0;
    }
    return 1;
}

void display_fast(void) { g_fast = 1; }

void display_init(int headless, const char *dump_dir) {
#ifdef HAVE_SDL2
    g_headless = headless;
#else
    (void)headless;
    g_headless = 1;
#endif
    g_stop = getenv("OUTBREAK_STOP") ? atoi(getenv("OUTBREAK_STOP")) : 0;     /* tests: end there */
    g_dump_dir = dump_dir;
}

static int using_gpu(void) { return gs_ren == &gpu_renderer; }

#ifdef HAVE_SDL2
static int sdl_video(void) {
    static int done;
    if (done) return 1;
    SDL_SetHint(SDL_HINT_WINDOWS_DPI_SCALING, "1");     /* sharp on a screen set to 150% */
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) {
        log_warn("display: SDL_Init failed (%s); running without a window", SDL_GetError());
        return 0;
    }
    done = 1;
    return 1;
}

static int open_gpu(int hidden) {
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);
    g_win = SDL_CreateWindow("Biohazard Outbreak", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1280, 960,
                             SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI | (hidden ? SDL_WINDOW_HIDDEN : 0));
    if (g_win) g_gl = SDL_GL_CreateContext(g_win);
    if (!g_gl) {
        log_warn("gpu: no OpenGL 3.3 (%s)", SDL_GetError());
    } else if (gpu_init(SDL_GL_GetProcAddress)) {
        /* wait for the screen, unless it's slower than the game's 59.94 */
        SDL_DisplayMode m = {0};
        int slow = SDL_GetCurrentDisplayMode(SDL_GetWindowDisplayIndex(g_win), &m) == 0 &&
                   m.refresh_rate && m.refresh_rate < 59;
        int vsync = !g_fast && !hidden && !slow && SDL_GL_SetSwapInterval(1) == 0;
        if (!vsync) SDL_GL_SetSwapInterval(0);
        if (!hidden) log_info("display: the screen has %d pictures a second; %s for it", m.refresh_rate, vsync ? "waiting" : "not waiting");
        return 1;
    }
    if (g_gl) SDL_GL_DeleteContext(g_gl);
    if (g_win) SDL_DestroyWindow(g_win);
    g_gl = NULL;
    g_win = NULL;
    return 0;
}
#endif

static void show_choice(void) {
    char s[200];
    if (using_gpu()) snprintf(s, sizeof s, "graphics card, %s resolution (x%d)", g_resolution == 1 ? "original" : g_resolution ? "fixed" : "the window's", gpu_scale());
    else snprintf(s, sizeof s, "software renderer");
    log_info("display: %s", s);
#ifdef HAVE_SDL2
    if (g_win) {
        char t[256];
        snprintf(t, sizeof t, "Biohazard Outbreak - %s", s);
        SDL_SetWindowTitle(g_win, t);
    }
#endif
}

/* The first time the game sets the GS up. */
void display_open(void) {
    static int opened;
    int gpu = 0;
    if (opened) return;
    opened = 1;
#ifdef HAVE_SDL2
    const int said = g_want_gpu >= 0;
#endif
    if (g_want_gpu < 0) g_want_gpu = !g_headless;
    if (g_headless) {
        if (g_resolution < 0) g_resolution = 0;
        if (!g_want_gpu) return;
        if (gl_headless_context()) gpu = gpu_init(gl_headless_proc);
#ifdef HAVE_SDL2
        else gpu = sdl_video() && open_gpu(1);
#endif
        if (!gpu) log_warn("gpu: not available here: the software renderer draws");
        else {
            gpu_set_scale(g_resolution ? g_resolution : 1);
            gs_use_renderer(&gpu_renderer);
            show_choice();
        }
        return;
    }
#ifdef HAVE_SDL2
    if (!sdl_video()) {
        g_headless = 1;
        return;
    }
    /* what the player chose, unless the command line says otherwise */
    settings_load("settings.txt");
    if (g_resolution < 0) g_resolution = settings.resolution;
    if (g_want_gpu) {
        gpu = open_gpu(0);
        if (gpu && (said || !settings.software)) gs_use_renderer(&gpu_renderer);
        else if (gpu) log_info("display: settings.txt asks for the software renderer");
        else log_warn("gpu: the graphics card renderer couldn't start: the software renderer draws");
    }
    if (!gpu) {
        g_win = SDL_CreateWindow("Biohazard Outbreak", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1280, 960,
                                 SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
        SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "linear");
        g_ren = SDL_CreateRenderer(g_win, -1, SDL_RENDERER_ACCELERATED);
        if (!g_ren) g_ren = SDL_CreateRenderer(g_win, -1, 0);
    }
    g_next_tick = SDL_GetPerformanceCounter();
    if (settings.fullscreen) display_set_fullscreen(1);
    options_init(g_win, g_gl, g_ren);
    log_info("display: window open");
    show_choice();
#endif
}

static uint32_t hash_pixels(int n) {
    uint32_t h = 2166136261u;
    for (int i = 0; i < n; i++) h = (h ^ g_pixels[i]) * 16777619u;
    return h;
}

static void write_ppm(const char *path, const uint32_t *p, int w, int h) {
    FILE *f = fopen(path, "wb");
    if (!f) return;
    fprintf(f, "P6\n%d %d\n255\n", w, h);
    for (int i = 0; i < w * h; i++) {
        uint8_t rgb[3] = {(uint8_t)(p[i] >> 16), (uint8_t)(p[i] >> 8), (uint8_t)p[i]};
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
}

/* The picture as the graphics card drew it, at its own resolution. */
static uint32_t *grab_big(int *w, int *h) {
    static uint32_t *big;
    const size_t max = (size_t)8192 * 4096;
    if (!big) big = malloc(max * 4);
    return big && gpu_read_display(big, w, h, max) ? big : NULL;
}

static void dump_frame(int w, int h, const char *tag) {
    if (!g_dump_dir) return;
    char path[512];
    snprintf(path, sizeof path, "%s/frame_%05d%s.ppm", g_dump_dir, g_frame, tag);
    uint32_t *big = using_gpu() && gpu_scale() > 1 ? grab_big(&w, &h) : NULL;
    write_ppm(path, big ? big : g_pixels, w, h);
    g_dumped++;
    log_info("display: wrote %s", path);
}

static int grab(int *w, int *h) {
    if (!gs_read_display(g_pixels, w, h, MAX_W, MAX_H)) return 0;
    if (improve_hidden())
        for (int i = 0; i < *w * *h; i++) g_pixels[i] = 0xFF000000u;
    return 1;
}

/* The picture on screen now, for remote.c. */
void display_shot(const char *path) {
    int w, h;
    if (grab(&w, &h)) write_ppm(path, g_pixels, w, h);
}

/* Pictures between the game's steps, from the next one on. */
static void choose_between(void) {
    const int on = using_gpu() && pc_improved(PC_SMOOTH);
    gpu_set_between(on);
    vu1_between(on);
}

#ifdef HAVE_SDL2
/* How long the work for a v-blank takes, in the log every ten seconds. */
static struct {
    int n, late;
    double sum, most, show;             /* ms: the game and its drawing; handing the picture over (and waiting for the screen) */
    uint64_t work_from, since;
} g_time;

static void time_report(uint64_t now, uint64_t shown, uint64_t freq) {
    GpuStats s;
    double ms = (double)(now - g_time.work_from) * 1000.0 / (double)freq;
    g_time.show += (double)(shown - now) * 1000.0 / (double)freq;
    if (!g_time.since) g_time.since = now;
    g_time.n++;
    g_time.sum += ms;
    if (ms > g_time.most) g_time.most = ms;
    g_time.late += ms > 16.7;
    if (g_time.n < 600) return;
    char card[200] = "";
    if (using_gpu()) {
        gpu_stats(&s);
        snprintf(card, sizeof card, "; the card %.1f ms; %u primitives, %u draws, %u textures, %u read back, %u loaded, %u copied, %u between steps; x%d", s.ms, s.primitives,
                 s.draws, s.textures, s.readbacks, s.loads, s.copies, s.between, gpu_scale());
    }
    log_info("speed: %.1f v-blanks a second; work %.2f ms each, at most %.1f, %d too long; showing it %.2f ms%s", (double)g_time.n * (double)freq / (double)(now - g_time.since),
             g_time.sum / g_time.n, g_time.most, g_time.late, g_time.show / g_time.n, card);
    memset(&g_time, 0, sizeof g_time);
    g_time.since = now;
}

static void window_size(int *w, int *h) {
    if (g_gl) SDL_GL_GetDrawableSize(g_win, w, h);
    else SDL_GetWindowSize(g_win, w, h);
}

/* The window's shape for the pictures that are begun from now on: 4:3, or up to 16:9 (improve.c). */
static void choose_shape(int ww, int wh) {
    int ratio = wh > 0 ? (int)((int64_t)ww * 3000 / (wh * 4)) : 1000;
    if (ratio > 1333) ratio = 1333;
    const int wide = using_gpu() && ratio > 1010 && pc_improved(PC_WIDE);
    gs_set_shape(wide ? improve_shape() : GS_WHOLE, wide ? ratio : 1000);
}

/* The window's resolution: the least whole multiple of the original's 512x448 that fills it. */
static void choose_scale(int ww, int wh) {
    int s = g_resolution;
    if (s == 0) {
        const int wide = pc_improved(PC_WIDE);      /* its shape is wider, its pixels are as many */
        int most = wide ? wh * 16 / 9 : wh * 4 / 3, vw = ww < most ? ww : most, vh = wide ? (wh < ww * 3 / 4 ? wh : ww * 3 / 4) : vw * 3 / 4;
        s = (vw + 511) / 512;
        if ((vh + 447) / 448 > s) s = (vh + 447) / 448;
    }
    if (s < 1) s = 1;
    if (s > gpu_max_scale()) s = gpu_max_scale();
    if (s != gpu_scale()) {
        gpu_set_scale(s);
        show_choice();
    }
}

static void present(void) {
    int w = 0, h = 0, ww, wh, have = 1;
    if (!using_gpu()) have = grab(&w, &h);
    window_size(&ww, &wh);
    if (g_gl) {
        if (ww < 1 || wh < 1) return;
        if (using_gpu()) {
            choose_scale(ww, wh);
            choose_shape(ww, wh);
            gpu_set_fine(pc_improved(PC_MOVIES));
            gpu_vblank();
            choose_between();
            static const uint32_t black[4] = {0xFF000000u, 0xFF000000u, 0xFF000000u, 0xFF000000u};
            if (improve_hidden()) gpu_present(ww, wh, black, 2, 2);
            else gpu_present(ww, wh, NULL, 0, 0);
        } else if (have) {
            gpu_present(ww, wh, g_pixels, w, h);
        }
        options_draw();
        SDL_GL_SwapWindow(g_win);
        return;
    }
    if (!have) return;
    if (!g_tex || w != 640 || h != 448) {
        if (g_tex) SDL_DestroyTexture(g_tex);
        g_tex = SDL_CreateTexture(g_ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, w, h);
    }
    SDL_UpdateTexture(g_tex, NULL, g_pixels, w * 4);
    SDL_RenderClear(g_ren);
    SDL_GetRendererOutputSize(g_ren, &ww, &wh);
    SDL_Rect to = {0, 0, ww < wh * 4 / 3 ? ww : wh * 4 / 3, wh < ww * 3 / 4 ? wh : ww * 3 / 4};    /* a TV's 4:3, whatever the picture's size */
    to.x = (ww - to.w) / 2;
    to.y = (wh - to.h) / 2;
    SDL_RenderCopy(g_ren, g_tex, NULL, &to);
    options_draw();
    SDL_RenderPresent(g_ren);
}

/* F12: what is being drawn, for whoever looks into it: the picture, and the GS's packets of the next
   frames (tools/dev/gsreplay draws them again). */
static void keep_report(void) {
    char path[64];
    int w, h;
    uint32_t *p = using_gpu() ? grab_big(&w, &h) : grab(&w, &h) ? g_pixels : NULL;
    snprintf(path, sizeof path, "report-%06d.bmp", g_frame);
    if (p) {
        SDL_Surface *s = SDL_CreateRGBSurfaceFrom(p, w, h, 32, w * 4, 0xFF0000, 0xFF00, 0xFF, 0);
        if (s) {
            SDL_SaveBMP(s, path);
            SDL_FreeSurface(s);
        }
    }
    snprintf(path, sizeof path, "report-%06d.gsc", g_frame);
    gs_capture(path, 4);
    log_info("display: wrote %s and its picture (%s)", path, gs_ren->name);
}

void pc_pad_sdl_event(const void *ev);
void pc_pad_wait_release(void);
void pc_pad_quiet(void);

int display_has_gpu(void) { return g_gl != NULL; }
int display_is_software(void) { return !using_gpu(); }
void display_set_software(int on) {
    if (!g_gl || on == !using_gpu()) return;
    gs_use_renderer(on ? &gsr_software : &gpu_renderer);
    show_choice();
}
int display_resolution(void) { return g_resolution; }
void display_set_resolution(int r) { g_resolution = r; }        /* present() does the rest */
int display_max_resolution(void) { return g_gl ? gpu_max_scale() : 1; }
int display_scale(void) { return g_gl ? gpu_scale() : 1; }
int display_fullscreen(void) { return (SDL_GetWindowFlags(g_win) & SDL_WINDOW_FULLSCREEN_DESKTOP) == SDL_WINDOW_FULLSCREEN_DESKTOP; }
void display_set_fullscreen(int on) { SDL_SetWindowFullscreen(g_win, on ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0); }

static void key(SDL_Scancode k) {
    switch (k) {
    case SDL_SCANCODE_F9:
        if (!g_gl) log_info("display: without OpenGL there is only the software renderer");
        display_set_software(using_gpu());
        break;
    case SDL_SCANCODE_F10:
        if (using_gpu()) g_resolution = g_resolution == 1 ? 0 : 1;
        break;
    case SDL_SCANCODE_F11: display_set_fullscreen(!display_fullscreen()); break;
    case SDL_SCANCODE_F12: keep_report(); break;
    default: break;
    }
}

static void pump(void) {
    static uint32_t moved;      /* when the mouse was last moved: its pointer shows for two seconds, never in full screen */
    static int shown = 1;
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_MOUSEMOTION) moved = SDL_GetTicks();
        if (e.type == SDL_WINDOWEVENT && (e.window.event == SDL_WINDOWEVENT_FOCUS_LOST || e.window.event == SDL_WINDOWEVENT_FOCUS_GAINED))
            audio_in_front(e.window.event == SDL_WINDOWEVENT_FOCUS_GAINED);
        if (e.type == SDL_MOUSEMOTION && SDL_GetRelativeMouseMode()) camera3_mouse(e.motion.xrel, e.motion.yrel);
        const int theirs = options_event(&e);
        if (!theirs || e.type == SDL_CONTROLLERDEVICEADDED || e.type == SDL_CONTROLLERDEVICEREMOVED) pc_pad_sdl_event(&e);
        if (!theirs && e.type == SDL_KEYDOWN && !e.key.repeat) key(e.key.keysym.scancode);
        if (e.type == SDL_QUIT) {
            log_info("display: window closed");
            exit(0);
        }
    }
    /* third person: the mouse turns the camera, so it stays in the window until a menu comes up or another window is in front */
    const int keep = camera3_turns() && !options_open() && SDL_GetKeyboardFocus() == g_win;
    if (keep != (SDL_GetRelativeMouseMode() == SDL_TRUE)) {
        SDL_SetRelativeMouseMode(keep ? SDL_TRUE : SDL_FALSE);
        SDL_FlushEvent(SDL_MOUSEMOTION);
    }
    int show = options_open() || (!display_fullscreen() && SDL_GetTicks() - moved < 2000);
    if (show != shown) SDL_ShowCursor(shown = show);
}

/* The game stands still while the options window is open; with its page "Camera" only the camera goes on, so that one sees what one changes. */
static void wait_for_options(void) {
    static int waiting;
    if (options_open() && lobby_in_match()) {   /* online nobody can stop the time: the match goes on behind it */
        pc_pad_wait_release();
        return;
    }
    if (options_open()) {
        if (!waiting) pc_pad_quiet(), audio_pause(1);
        waiting = 1;
        pc_pad_wait_release();
        while (options_open() && !options_live()) {
            present();
            pump();
            lobby_step();
            if (lobby_begins()) options_close();
            SDL_Delay(5);
        }
        if (options_open()) return;
    }
    if (!waiting) return;
    waiting = 0;
    audio_pause(0);
    pc_pad_wait_release();
    memset(&g_time, 0, sizeof g_time);
    g_next_tick = SDL_GetPerformanceCounter();
}
#endif

void display_vsync(void) {
    int w, h;
    g_frame++;
    if (g_stop && g_frame >= g_stop) {
        log_info("display: stopping at frame %d", g_frame);
        vu1_report();
        exit(0);
    }
    static int skip = -1;               /* tests: OUTBREAK_SKIP=n draws nothing before v-blank n (it is slow without a graphics card) */
    if (skip < 0) skip = getenv("OUTBREAK_SKIP") ? atoi(getenv("OUTBREAK_SKIP")) : 0;
    if (skip) pc_skip_draw = g_frame < skip;
    if (g_headless) {
        static int ratio = -1;          /* tests: what a window of this shape (OUTBREAK_WIDE=1333: 16:9) would ask for, for captures */
        if (ratio < 0) ratio = getenv("OUTBREAK_WIDE") ? atoi(getenv("OUTBREAK_WIDE")) : 0;
        if (ratio > 0) gs_set_shape(improve_shape(), ratio);
        if (using_gpu()) {
            /* tests: OUTBREAK_SHOTS=from-to writes what every v-blank would show, the pictures between two steps too */
            static int from = -1, to;
            if (from < 0 && (!getenv("OUTBREAK_SHOTS") || sscanf(getenv("OUTBREAK_SHOTS"), "%d-%d", &from, &to) != 2)) from = to = 0;
            gpu_vblank();
            choose_between();
            uint32_t *p = g_frame >= from && g_frame < to ? grab_big(&w, &h) : NULL;
            if (p) {
                char path[64];
                snprintf(path, sizeof path, "shot_%06d.ppm", g_frame);
                write_ppm(path, p, w, h);
            }
        }
        if (!g_dump_dir) {
            if (using_gpu()) gs_ren->finish();
            return;
        }
        if (!grab(&w, &h)) return;
        uint32_t hs = hash_pixels(w * h);
        if (hs != g_last_hash) {
            g_last_hash = hs;
            dump_frame(w, h, "");
        }
        return;
    }
#ifdef HAVE_SDL2
    if (g_win) {
        uint64_t freq = SDL_GetPerformanceFrequency(), now = SDL_GetPerformanceCounter();
        present();
        if (g_time.work_from) time_report(now, SDL_GetPerformanceCounter(), freq);
        pump();
        wait_for_options();
        now = SDL_GetPerformanceCounter();
        g_next_tick += (uint64_t)((double)freq * 1001.0 / 60000.0);    /* NTSC field rate */
        if (g_fast) g_next_tick = now;
        if (g_next_tick > now) SDL_Delay((uint32_t)((g_next_tick - now) * 1000 / freq));
        else g_next_tick = now;
        g_time.work_from = SDL_GetPerformanceCounter();
    }
#endif
}

void display_message(const char *title, const char *text) {
#ifdef HAVE_SDL2
    if (!g_win) return;
    SDL_SetWindowFullscreen(g_win, 0);
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, title, text, g_win);
#else
    (void)title, (void)text;
#endif
}

void display_hold(const char *why) {
    int w, h;
    if (!grab(&w, &h)) return;
    if (g_headless) {
        dump_frame(w, h, "_final");
        return;
    }
#ifdef HAVE_SDL2
    char title[256];
    snprintf(title, sizeof title, "Biohazard Outbreak - stopped: %s (close to exit)", why);
    SDL_SetWindowTitle(g_win, title);
    for (;;) {
        present();
        pump();
        SDL_Delay(50);
    }
#endif
}
