/* A developer's remote control, for tools/dev/player (a script that plays the game through its pad).
 * Only in Linux test builds (cmake -DOUTBREAK_REMOTE=ON); `--remote SOCKET` connects to a Unix socket
 * the script listens on. The game then stops after a v-blank until it is told how to go on:
 *
 *   run N BUTTONS [LX LY]   N v-blanks with these buttons (hex, pad.c's bits) and stick   -> ok VBLANK
 *   key 0|1 NAME            lets go of a key of the keyboard or mouse, or holds it (keys.c)
 *   snap FIFO               a snapshot: this process stays as it is and a copy goes on. A byte written to
 *                           FIFO makes another copy go on from there ('q': the snapshot ends)   -> ok VBLANK
 *   exit                    ends this copy (before going back to a snapshot)
 *   draw 0|1                draw or leave drawing out (about ten times quicker)
 *   shot FILE.ppm           the picture on screen
 *   capture N FILE          the next N v-blanks' GS packets, for tools/dev/gsreplay
 *   flood R OFF CELL MASK SKIP SPHERE FLOOR LINE X Y Z   the places we can walk to from there, on a grid (the game's own
 *                           wall and floor tests, by their addresses)   -> ok COUNT NODES
 *   call ADDR ARGS...       calls a function (words, hex)   -> ok EAX ST0
 *
 * The script reads and writes the game's memory itself, through /proc/PID/mem. A crash is reported as
 * "crash SIGNAL EIP ADDRESS CALLS..." and the process stays, for gdb.
 */
#define _GNU_SOURCE
#include "remote.h"
int pc_skip_draw;
#ifdef OUTBREAK_REMOTE
#include "gs.h"
#include "keys.h"
#include "log.h"
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <ucontext.h>
#include <unistd.h>

extern uint32_t pc_vblank_count;
void display_shot(const char *path);
void iso_reopen(void);
uint16_t pc_remote_buttons;
uint8_t pc_remote_stick[4] = {0x80, 0x80, 0x80, 0x80};
static int g_fd = -1;
int remote_on(void) { return g_fd >= 0; }
static uint32_t g_left;                 /* v-blanks until the next command */
static uint32_t g_scratch[4096];        /* room for the arguments of `call` */

static void say(const char *s) {
    size_t n = strlen(s);
    if (write(g_fd, s, n) != (ssize_t)n) _exit(1);
}

static void crashed(int sig, siginfo_t *si, void *ctx) {
    extern char __executable_start[], etext[];
    const ucontext_t *u = ctx;
    const uint32_t *sp = (const uint32_t *)(uintptr_t)u->uc_mcontext.gregs[REG_ESP];
    char line[1024];
    int n = snprintf(line, sizeof line, "crash %d %08x %08x", sig, (unsigned)u->uc_mcontext.gregs[REG_EIP],
                     (unsigned)(uintptr_t)si->si_addr);
    for (int i = 0, k = 0; i < 1024 && k < 30; i++)
        if (sp[i] > (uintptr_t)__executable_start && sp[i] < (uintptr_t)etext) {
            n += snprintf(line + n, sizeof line - (size_t)n, " %08x", (unsigned)sp[i]);
            k++;
        }
    line[n++] = '\n';
    line[n] = 0;
    fputs(line, stderr);
    say(line);
    for (;;) pause();
}

void remote_init(const char *path) {
    struct sockaddr_un a = {.sun_family = AF_UNIX};
    snprintf(a.sun_path, sizeof a.sun_path, "%s", path);
    g_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (g_fd < 0 || connect(g_fd, (struct sockaddr *)&a, sizeof a) != 0) {
        log_error("remote: can't connect to %s", path);
        exit(1);
    }
    struct sigaction sa = {.sa_sigaction = crashed, .sa_flags = SA_SIGINFO | SA_ONSTACK};
    static char stack[65536];
    stack_t ss = {.ss_sp = stack, .ss_size = sizeof stack};
    sigaltstack(&ss, NULL);
    sigaction(SIGSEGV, &sa, NULL);
    sigaction(SIGBUS, &sa, NULL);
    sigaction(SIGFPE, &sa, NULL);
    sigaction(SIGILL, &sa, NULL);
    sigaction(SIGABRT, &sa, NULL);
    signal(SIGCHLD, SIG_IGN);
    keys_load(NULL);
}

/* Where one can walk from a place, on a grid: each place's floor and which of its 8 neighbours it leads to. */
typedef struct {
    int16_t i, j;
    float y;
    int32_t to[8];
} FloodNode;
#define FLOOD_MAX 60000
static FloodNode g_flood[FLOOD_MAX];
static int32_t g_flood_next[FLOOD_MAX], g_flood_head[65536];
typedef int32_t (*SphereFn)(float r, float *from, float *to, float *n, float *push, float *q, uint32_t want, uint32_t skip, int32_t open);
typedef float (*FloorFn)(const float *p, uint8_t *kind, int32_t want);
typedef int8_t (*LineFn)(const float *from, const float *to, int32_t want, int32_t skip, int32_t *which);

static int flood(float r, float off, float cell, uint32_t mask, uint32_t skip, SphereFn sphere, FloorFn floor_at, LineFn line, const float *at) {
    static const int dx[8] = {1, -1, 0, 0, 1, 1, -1, -1}, dz[8] = {0, 0, 1, -1, 1, -1, 1, -1};
    int n = 1;
    memset(g_flood_head, -1, sizeof g_flood_head);
    g_flood[0].i = (int16_t)(at[0] / cell + (at[0] < 0 ? -.5f : .5f));
    g_flood[0].j = (int16_t)(at[2] / cell + (at[2] < 0 ? -.5f : .5f));
    g_flood[0].y = at[1];
    g_flood_next[0] = -1;
    g_flood_head[(uint16_t)(g_flood[0].i * 251 + g_flood[0].j)] = 0;
    for (int k = 0; k < n; k++) {
        FloodNode *a = &g_flood[k];
        for (int d = 0; d < 8; d++) {
            float p[4] = {(float)(a->i + dx[d]) * cell, a->y + 60.0f, (float)(a->j + dz[d]) * cell, 0}, s[4], o1[4], o2[4], o3[4];
            float f0[4] = {(float)a->i * cell, a->y + 60.0f, (float)a->j * cell, 0}, y;
            uint8_t kind;
            int32_t which;
            a->to[d] = -1;
            y = floor_at(p, &kind, 0xFF);
            if (y > a->y + 59.0f || y < a->y - 60.0f) continue;
            s[0] = p[0]; s[1] = y + off; s[2] = p[2]; s[3] = 0;
            if (k == 0) memcpy(o3, s, 16);
            if (sphere(r, s, s, o1, o2, o3, mask, skip, 0)) continue;
            {   /* halfway too: round a corner */
                float h[4] = {(s[0] + (float)a->i * cell) / 2, (y + a->y) / 2 + off, (s[2] + (float)a->j * cell) / 2, 0};
                if (k && sphere(r * .92f, h, h, o1, o2, o3, mask, skip, 0)) continue;
            }
            p[1] = y + 60.0f;
            if (line(f0, p, (int32_t)mask, (int32_t)skip, &which)) continue;
            uint16_t h = (uint16_t)((a->i + dx[d]) * 251 + a->j + dz[d]);
            int b = g_flood_head[h];
            while (b >= 0 && !(g_flood[b].i == a->i + dx[d] && g_flood[b].j == a->j + dz[d] && g_flood[b].y > y - 40 && g_flood[b].y < y + 40)) b = g_flood_next[b];
            if (b < 0) {
                if (n == FLOOD_MAX) continue;
                b = n++;
                g_flood[b].i = (int16_t)(a->i + dx[d]);
                g_flood[b].j = (int16_t)(a->j + dz[d]);
                g_flood[b].y = y;
                g_flood_next[b] = g_flood_head[h];
                g_flood_head[h] = b;
            }
            a->to[d] = b;
        }
    }
    return n;
}

static int read_line(char *s, int max) {
    int n = 0;
    while (n < max - 1) {
        if (read(g_fd, s + n, 1) != 1) _exit(0);
        if (s[n] == '\n') break;
        n++;
    }
    s[n] = 0;
    return n;
}

static void snapshot(const char *fifo) {
    pid_t p = fork();
    if (p == 0) {
        iso_reopen();
        return;
    }
    int f = open(fifo, O_RDWR);
    char c;
    while (read(f, &c, 1) == 1) {
        if (c == 'q') break;
        if (fork() == 0) {
            close(f);
            iso_reopen();
            return;
        }
    }
    _exit(0);
}

void remote_vblank(void) {
    char s[1024], out[128];
    static int first = 1;
    if (g_fd < 0) return;
    if (first) {
        first = 0;
        snprintf(out, sizeof out, "hello %d %u\n", (int)getpid(), (unsigned)(uintptr_t)g_scratch);
        say(out);
    } else {
        if (g_left && --g_left) return;
        snprintf(out, sizeof out, "ok %u\n", pc_vblank_count);
        say(out);
    }
    for (;;) {
        unsigned a, b, lx = 0x80, ly = 0x80;
        read_line(s, sizeof s);
        if (sscanf(s, "run %u %x %u %u", &a, &b, &lx, &ly) >= 2) {
            g_left = a ? a : 1;
            pc_remote_buttons = (uint16_t)b;
            pc_remote_stick[2] = (uint8_t)lx;
            pc_remote_stick[3] = (uint8_t)ly;
            return;
        }
        if (!strncmp(s, "snap ", 5)) {
            snapshot(s + 5);
            snprintf(out, sizeof out, "ok %d\n", (int)getpid());
        } else if (!strcmp(s, "exit")) {
            _exit(0);
        } else if (sscanf(s, "draw %u", &a) == 1) {
            pc_skip_draw = !a;
            strcpy(out, "ok\n");
        } else if (sscanf(s, "key %u %n", &a, (int *)&b) == 1) {
            keys_event(keys_number(s + b), a != 0, pc_vblank_count);
            strcpy(out, "ok\n");
        } else if (!strncmp(s, "shot ", 5)) {
            display_shot(s + 5);
            strcpy(out, "ok\n");
        } else if (sscanf(s, "capture %u %n", &a, (int *)&b) == 1) {
            gs_capture(s + b, a);
            strcpy(out, "ok\n");
        } else if (!strncmp(s, "flood ", 6)) {
            float r, off, cell, at[3];
            unsigned m, k, f[3];
            if (sscanf(s + 6, "%f %f %f %x %x %x %x %x %f %f %f", &r, &off, &cell, &m, &k, &f[0], &f[1], &f[2], &at[0], &at[1], &at[2]) == 11)
                snprintf(out, sizeof out, "ok %d %u\n", flood(r, off, cell, m, k, (SphereFn)(uintptr_t)f[0], (FloorFn)(uintptr_t)f[1], (LineFn)(uintptr_t)f[2], at),
                         (unsigned)(uintptr_t)g_flood);
            else strcpy(out, "what?\n");
        } else if (!strncmp(s, "call ", 5)) {
            uint32_t w[12] = {0};
            char *p = s + 5;
            for (int i = 0; i < 12 && *p; i++) w[i] = (uint32_t)strtoul(p, &p, 16);
            uint32_t eax;
            float st0 = 0;
            struct { uint32_t control, status, tag, rest[4]; } env;
            eax = ((uint32_t (*)(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t))(uintptr_t)w[0])(
                w[1], w[2], w[3], w[4], w[5], w[6], w[7], w[8], w[9], w[10]);
            __asm__ volatile("fnstenv %0\n\tfldenv %0" : "=m"(env));
            if ((env.tag & 0xFFFF) != 0xFFFF) __asm__ volatile("fstps %0\n\tfninit" : "=m"(st0));
            snprintf(out, sizeof out, "ok %u %.9g\n", eax, (double)st0);
        } else {
            snprintf(out, sizeof out, "what? %.80s\n", s);
        }
        say(out);
    }
}
#endif
