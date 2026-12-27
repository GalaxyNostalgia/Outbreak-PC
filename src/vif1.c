/* VIF1: unpacks the game's 3D packets into VU1's data memory (with its double buffering) and starts
 * the programs; DIRECT data goes to the GS. The programs themselves are native code (vu1.cpp): the
 * micro code the game uploads only tells which one is meant.
 */
#include "vif1.h"
#include "remote.h"
#include "gs.h"
#include "log.h"

#include <string.h>

VuQword vu1_mem[1024];
uint32_t vu1_constants_version;

static struct {
    uint32_t cmd, code;       /* command waiting for data */
    uint32_t need, have;      /* words of data it takes, and has so far */
    uint32_t cl, wl;          /* STCYCL */
    uint32_t base, ofs, tops, top, dbf, itops, itop;
    uint32_t mode, mask, row[4], col[4];
    uint32_t buf[4 * 256 + 4];
    uint32_t micro_end;
    uint64_t hash;
    int new_program;
} vif = {.cl = 4, .wl = 4};

static uint32_t unpack_words(uint32_t code) {
    uint32_t num = (code >> 16) & 0xFF, vn = (code >> 26) & 3, vl = (code >> 24) & 3;
    uint32_t reads, bits;
    if (num == 0) num = 256;
    reads = num;
    if (vif.wl > vif.cl) reads = vif.cl * (num / vif.wl) + (num % vif.wl < vif.cl ? num % vif.wl : vif.cl);
    bits = (vn == 3 && vl == 3) ? 16 : (32u >> vl) * (vn + 1);
    return (bits * reads + 31) / 32;
}

static void unpack(void) {
    uint32_t code = vif.code, num = (code >> 16) & 0xFF, vn = (code >> 26) & 3, vl = (code >> 24) & 3;
    uint32_t addr = code & 0x3FF, usn = code & 0x4000, masked = code & 0x10000000, cyc = 0;
    const uint8_t *s = (const uint8_t *)vif.buf;
    if (num == 0) num = 256;
    if (code & 0x8000) addr += vif.tops;
    else if (addr < vif.base) vu1_constants_version++;
    for (uint32_t k = 0; k < num; k++) {
        VuQword *q = &vu1_mem[addr & 1023];
        uint32_t v[4] = {0, 0, 0, 0};
        if (vif.wl <= vif.cl || cyc < vif.cl) {
            if (vn == 3 && vl == 3) {                      /* V4-5: RGBA 5551 */
                uint32_t c = s[0] | s[1] << 8;
                v[0] = (c & 31) << 3; v[1] = (c >> 5 & 31) << 3; v[2] = (c >> 10 & 31) << 3; v[3] = (c >> 15) << 7;
                s += 2;
            } else {
                for (uint32_t c = 0; c <= vn; c++) {
                    if (vl == 0) { memcpy(&v[c], s, 4); s += 4; }
                    else if (vl == 1) { v[c] = usn ? (uint32_t)(s[0] | s[1] << 8) : (uint32_t)(int16_t)(s[0] | s[1] << 8); s += 2; }
                    else { v[c] = usn ? s[0] : (uint32_t)(int8_t)s[0]; s += 1; }
                }
                if (vn == 0) v[1] = v[2] = v[3] = v[0];
                if (vn == 1) { v[2] = v[0]; v[3] = v[1]; }
            }
        }
        for (uint32_t c = 0; c < 4; c++) {
            uint32_t m = masked ? (vif.mask >> ((cyc < 3 ? cyc : 3) * 8 + c * 2)) & 3 : 0;
            if (m == 0) {
                if (vif.mode && !(vn == 3 && vl == 3)) {
                    v[c] += vif.row[c];
                    if (vif.mode == 2) vif.row[c] = v[c];
                }
                q->u[c] = v[c];
            } else if (m == 1) q->u[c] = vif.row[c];
            else if (m == 2) q->u[c] = vif.col[cyc < 3 ? cyc : 3];
        }
        addr++;
        cyc++;
        if (vif.cl >= vif.wl) {
            if (cyc == vif.wl) { addr += vif.cl - vif.wl; cyc = 0; }
        } else if (cyc == vif.wl) cyc = 0;
    }
}

static void run(int entry) {
    if (vif.new_program) {
        vu1_program(vif.hash, vif.micro_end);
        vif.new_program = 0;
    }
    vif.top = vif.tops;
    vif.itop = vif.itops;
    vif.dbf ^= 1;
    vif.tops = vif.base + (vif.dbf ? vif.ofs : 0);
    vu1_run(entry, vif.top, vif.itop);
}

static void micro_word(uint32_t w) {
    vif.hash = (vif.hash ^ w) * 0x100000001B3ull;
}

/* All of a command's data is in (or it has none). */
static void execute(void) {
    uint32_t cmd = vif.cmd, imm = vif.code & 0xFFFF;
    switch (cmd) {
    case 0x01: vif.cl = imm & 0xFF; vif.wl = (imm >> 8) & 0xFF; break;
    case 0x02: vif.ofs = imm & 0x3FF; vif.dbf = 0; vif.tops = vif.base; break;
    case 0x03:
        vif.base = imm & 0x3FF;
        vu1_constants_below(vif.base);
        break;
    case 0x04: vif.itops = imm & 0x3FF; break;
    case 0x05: vif.mode = imm & 3; break;
    case 0x14: case 0x15: run((int)imm); break;
    case 0x17: run(-1); break;
    case 0x20: vif.mask = vif.buf[0]; break;
    case 0x30: memcpy(vif.row, vif.buf, 16); break;
    case 0x31: memcpy(vif.col, vif.buf, 16); break;
    default:
        if (cmd >= 0x60 && !pc_skip_draw) unpack();
        break;
    }
}

static void command(uint32_t w) {
    uint32_t cmd = (w >> 24) & 0x7F, num = (w >> 16) & 0xFF, imm = w & 0xFFFF;
    vif.cmd = cmd;
    vif.code = w;
    vif.have = 0;
    vif.need = 0;
    switch (cmd) {
    case 0x20: vif.need = 1; break;                        /* STMASK */
    case 0x30: case 0x31: vif.need = 4; break;             /* STROW, STCOL */
    case 0x4A:                                             /* MPG */
        vif.need = 2 * (num ? num : 256);
        if (imm == 0) {                                    /* the game's programs all start at 0 */
            vif.hash = 0xCBF29CE484222325ull;
            vif.micro_end = 0;
        }
        vif.micro_end = imm + vif.need / 2;
        vif.new_program = 1;
        break;
    case 0x50: case 0x51: vif.need = 4 * (imm ? imm : 0x10000); break;   /* DIRECT(HL): GIF PATH2 */
    default:
        if (cmd >= 0x60) vif.need = unpack_words(w);
        else if (cmd > 0x07 && (cmd < 0x10 || cmd > 0x17)) log_warn("vif1: unknown command %02x", cmd);
        break;
    }
    if (vif.need == 0) execute();
}

void vif1_data(const uint32_t *p, uint32_t words) {
    while (words) {
        if (vif.need == vif.have) {
            command(*p++);
            words--;
            continue;
        }
        uint32_t n = vif.need - vif.have;
        if (n > words) n = words;
        if (vif.cmd == 0x50 || vif.cmd == 0x51) {
            /* whole quadwords straight on, a split one through the buffer */
            for (uint32_t i = 0; i < n;) {
                uint32_t at = (vif.have + i) & 3;
                if (at == 0 && n - i >= 4) {
                    uint32_t qw = (n - i) / 4;
                    gs_gif_write(p + i, qw);
                    i += qw * 4;
                } else {
                    vif.buf[at] = p[i++];
                    if (at == 3) gs_gif_write(vif.buf, 1);
                }
            }
        } else if (vif.cmd == 0x4A) {
            for (uint32_t i = 0; i < n; i++) micro_word(p[i]);
        } else if (vif.cmd < 0x60 || !pc_skip_draw) {
            memcpy(vif.buf + vif.have, p, n * 4);
        }
        p += n;
        words -= n;
        vif.have += n;
        if (vif.have == vif.need) execute();
    }
}
