/* C library functions the PS2's libc has and the host's doesn't. */
#include <ctype.h>
#include <stdint.h>
#include <string.h>

/* Sony libc: upper-cases ASCII letters in place, returns its argument. */
char *strupr(char *s) {
    for (char *p = s; *p; p++)
        if (*p >= 'a' && *p <= 'z') *p = (char)(*p - 0x20);
    return s;
}

/* memmove: the decompiled code calls it by its address. */
void *func_00107C00(void *d, const void *s, uint32_t n) { return memmove(d, s, n); }
