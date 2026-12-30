/* Biohazard Outbreak PC: entry point.
 *
 * Opens the user's disc image and calls the game's own main(), decompiled in the
 * decomp repo (decomp/src/<ELF>/main/main.c). The game's data comes from the user's
 * executable, converted at build time (tools/gen_data.py). The program stops at the
 * first function that isn't decompiled yet and names it.
 */
#ifdef _WIN32
#include <windows.h>
#endif
#include "audio.h"
#include "display.h"
#include "iso9660.h"
#include "log.h"
#include "overlay.h"
#include "disctext.h"
#include "stubs.h"
#include "remote.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef GAME_ELF
#error "build with -DGAME_ELF=\"SLPM_654.28\" (CMake sets it from OUTBREAK_GAME)"
#endif

extern uint32_t pc_vblank_count;

/* decompiled game code */
int func_001A8300(const char *name);           /* disc file size */
void func_001BC780(char *dst, const char *name); /* "cdrom0:\NAME;1" */
int func_001A87F0(int argc, char **argv);      /* the game's main() */
#include "quicksave.h"
void pc_mc2_set_dir(const char *dir);             /* mc2.c: where memory card saves go */

static int keep_going;          /* --keep-going */
static int tell_missing;        /* --tell-missing: a part that isn't made yet says so and closes (File 2's first builds) */

void pc_unimplemented(const char *name) {
    if (tell_missing && (!strncmp(name, "game__", 6) || !strncmp(name, "netwk__", 7) || !strncmp(name, "single__", 8))) {
        log_error("not made yet: %s (v-blank %u)", name, pc_vblank_count);
        fflush(stderr);
        display_message("Biohazard Outbreak File 2", name[0] == 'n'
            ? "Network play of File 2 isn't made yet in this build.\n\nThe game closes now."
            : "The scenarios of File 2 can't be played yet in this build.\n\nThe game closes now.");
        exit(3);
    }
    if (keep_going) {           /* leave it out, naming each one once */
        static const char *seen[2048];
        static int n;
        for (int i = 0; i < n; i++)
            if (seen[i] == name) return;
        if (n < (int)(sizeof seen / sizeof *seen)) seen[n++] = name;
        log_error("left out: %s isn't decompiled yet (v-blank %u)", name, pc_vblank_count);
        return;
    }
    log_error("the game called %s, which isn't decompiled yet", name);
    fflush(stderr);
    display_hold(name);        /* keep the last picture on screen until the window is closed */
    exit(3);
}

static int self_test(void) {
    static const char *files[] = {"PROG\\SUBMAIN.BIN", "PROG\\GAME.BIN", "PROG\\NETWK.BIN", "SYSTEM.CNF",
                                  "PROG\\EDITOR.BIN"};
    int fails = 0;
    char path[0x100];
    log_info("self-test: decompiled disc functions, running natively");
    func_001BC780(path, "prog\\game.bin");
    log_info("  func_001BC780(\"prog\\\\game.bin\") -> \"%s\"", path);
    if (strcmp(path, "cdrom0:\\PROG\\GAME.BIN;1") != 0) fails++;
    for (size_t i = 0; i < sizeof files / sizeof *files; i++) {
        IsoFile f;
        int want = iso_find(files[i], &f) == 0 ? (int)f.size : 0;
        int got = func_001A8300(files[i]);
        log_info("  func_001A8300(\"%s\") -> %d (disc: %d) %s", files[i], got, want, got == want ? "ok" : "MISMATCH");
        fails += got != want;
    }
    return fails;
}

void pc_pad_script(const char *spec);

#ifdef _WIN32
/* A crash on somebody's PC: where it was (the program always loads at the same address, so these
   can be looked up in the build with symbols), and what looks like the calls that led there. */
static LONG WINAPI crash_report(EXCEPTION_POINTERS *e) {
    extern char __executable_start[] __asm__("___ImageBase"), etext[] __asm__("_etext");
    const EXCEPTION_RECORD *r = e->ExceptionRecord;
    const uint32_t *sp = (const uint32_t *)(uintptr_t)e->ContextRecord->Esp;
    const uint32_t lo = (uint32_t)(uintptr_t)__executable_start + 0x1000, hi = (uint32_t)(uintptr_t)etext;
    log_error("crash %08lx at %08lx (%s %08lx), v-blank %u", r->ExceptionCode, (unsigned long)(uintptr_t)r->ExceptionAddress,
              r->NumberParameters > 1 && r->ExceptionInformation[0] ? "writing" : "reading",
              r->NumberParameters > 1 ? (unsigned long)r->ExceptionInformation[1] : 0ul, pc_vblank_count);
    fprintf(stderr, "[error] calls:");
    for (int i = 0, n = 0; i < 2048 && n < 40 && !IsBadReadPtr(sp + i, 4); i++)
        if (sp[i] > lo && sp[i] < hi) {
            fprintf(stderr, " %08x", (unsigned)sp[i]);
            n++;
        }
    fputc('\n', stderr);
    return EXCEPTION_EXECUTE_HANDLER;
}
static void crash_report_init(void) { SetUnhandledExceptionFilter(crash_report); }
#else
static void crash_report_init(void) {}
#endif

int main(int argc, char **argv) {
    const char *iso = NULL, *dump = NULL, *wav = NULL;
    int test = 0, headless = 0, fast = 0;
    setvbuf(stdout, NULL, _IONBF, 0);
    setvbuf(stderr, NULL, _IONBF, 0);       /* Windows buffers it into a file: a crash would lose the end */
    crash_report_init();
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--test")) test = 1;
        else if (!strcmp(argv[i], "--headless")) headless = 1;
        else if (!strcmp(argv[i], "--keep-going")) keep_going = 1;
        else if (!strcmp(argv[i], "--tell-missing")) tell_missing = 1;
        else if (!strcmp(argv[i], "--dump-frames") && i + 1 < argc) dump = argv[++i];
        else if (!strcmp(argv[i], "--dump-audio") && i + 1 < argc) wav = argv[++i];
        else if (!strcmp(argv[i], "--saves") && i + 1 < argc) {
            pc_mc2_set_dir(argv[++i]);
            quick_init(argv[i]);
        }
        else if (!strcmp(argv[i], "--input") && i + 1 < argc) pc_pad_script(argv[++i]);
        else if (!strcmp(argv[i], "--fast")) fast = 1, display_fast();
        else if (i + 1 < argc && display_option(argv[i], argv[i + 1])) i++;
#ifdef OUTBREAK_REMOTE
        else if (!strcmp(argv[i], "--remote") && i + 1 < argc) remote_init(argv[++i]);
#endif
        else if (argv[i][0] != '-') iso = argv[i];
    }
    if (!iso) {
        fprintf(stderr, "usage: %s [--test] [--headless] [--keep-going] [--dump-frames DIR] [--dump-audio FILE.wav] [--saves DIR] [--renderer gpu|software] [--resolution window|original|N] [--fast] [--input BUTTON@VBLANK+FRAMES,...] <your %s disc image.iso>\n",
                argv[0], GAME_ELF);
        return 2;
    }
    display_init(headless || test, dump);
    audio_init(headless || test || fast, test ? NULL : wav);     /* without a sound card, time goes by the v-blanks */
    if (sizeof(void *) != 4) {
        log_error("this must be a 32-bit build");
        return 1;
    }
    extern uintptr_t pc_game_memory_end(void);
    extern char D_00231A70[];
    if (pc_game_memory_end() > 0x10000000 || (uintptr_t)D_00231A70 > 0x10000000) {
        log_error("the program was loaded above 0x10000000; it must be linked at a low fixed address");
        return 1;
    }
    quick_init(NULL);
    if (iso_open(iso) != 0) return 1;
    IsoFile elf;
    if (iso_find(GAME_ELF, &elf) != 0) {
        log_error("%s isn't on this disc: is it the right game?", GAME_ELF);
        return 1;
    }
    if (test) {
        int fails = self_test();
        log_info("self-test %s", fails ? "FAILED" : "passed");
        return fails ? 1 : 0;
    }
    static char boot[] = "cdrom0:\\" GAME_ELF ";1";
    char *game_argv[] = {boot, NULL};
    if (pc_disc_text() != 0) return 1;      /* a translated disc's text goes into the overlays' data too */
    pc_overlays_init();
    log_info("starting the game: main(1, {\"%s\"})", boot);
    func_001A87F0(1, game_argv);
    return 0;
}
