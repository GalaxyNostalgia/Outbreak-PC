#include "disctext.h"
#include "iso9660.h"
#include "log.h"

#include <stdlib.h>
#include <string.h>

int pc_translated;

/* A pointer on the disc into a target's data, as it is in this program; NULL if it isn't one. */
static char *in_data(const PcDiscData *d, uint32_t v) {
    return v >= d->addr && v < d->addr + d->size ? d->data + (v - d->addr) : NULL;
}

/* A translation moves a few strings: pointers to them, from the same target's data or the main one's. */
static unsigned move_pointer(const PcDiscData *d, unsigned i, const unsigned char *disc) {
    const PcDiscData *in[2] = {d, &pc_disc_data[0]};
    uint32_t v;
    char *now, *want;
    memcpy(&v, disc + i, 4);
    memcpy(&now, d->data + i, sizeof now);
    for (int k = 0; k < 2; k++) {
        want = in_data(in[k], v);
        if (want && now >= in[k]->data && now < in[k]->data + in[k]->size) {
            if (want == now) return 0;
            memcpy(d->data + i, &want, sizeof want);
            return 1;
        }
    }
    return 0;
}

int pc_disc_text(void) {
    unsigned changed = 0, words = 0, moved = 0;
    unsigned char *all[32] = {0};
    int n = 0, bad = 0;

    for (; pc_disc_data[n].file && n < 32; n++) {
        const PcDiscData *d = &pc_disc_data[n];
        IsoFile f;
        all[n] = malloc(d->size);
        if (!all[n] || iso_find(d->file, &f) != 0 || iso_read(&f, d->offset, all[n], d->size) != (int64_t)d->size) {
            log_error("disc: can't read %s", d->file);
            bad = 1;
            break;
        }
        for (unsigned i = 0; i + 4 <= d->size; i += 4) {
            if (d->skip[i / 32] >> (i / 4 % 8) & 1) continue;
            words++;
            changed += memcmp(all[n] + i, d->data + i, 4) != 0;
        }
    }
    if (!bad && changed > words / 20) {     /* a translation changes about one word in a hundred */
        log_error("disc: this isn't the version of the game this program was built from (%u of %u words differ)",
                  changed, words);
        bad = 1;
    }
    for (int k = 0; k < n; k++) {
        const PcDiscData *d = &pc_disc_data[k];
        for (unsigned i = 0; !bad && changed && i + 4 <= d->size; i += 4) {
            if (!(d->skip[i / 32] >> (i / 4 % 8) & 1)) memcpy(d->data + i, all[k] + i, 4);
            else moved += move_pointer(d, i, all[k]);
        }
        free(all[k]);
    }
    if (bad) {
        free(all[n]);
        return -1;
    }
    if (changed) {
        pc_translated = 1;
        log_info("disc: translated text (%u words, %u pointers)", changed, moved);
    }
    return 0;
}
