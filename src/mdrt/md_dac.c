#include "md_dac.h"

#include <string.h>

/* Driver constants shared by both games' forms of the driver. */
enum {
    DAC_TABLE_DEFAULT = 0x019B, /* the first game's, if its code is not found */
    DAC_REQUEST_FIRST = 0x81,
    DAC_WINDOWED_FIRST = 5,     /* indices from here map the ROM window */
    DAC_BANKED_FIRST = 9,       /* indices from here read the table at ($1FF8) */
    DAC_BANKED_TABLE = 0x1FF8,
    DAC_WINDOW_BANK = 0x1FFA,
    DAC_MAX_BANK_STEPS = 16,
    DAC_MCLK_PER_T = 15,
    /* Z80 T-states from picking up a request to its first DAC write. */
    DAC_START_T = 1060,
    DAC_DJNZ_T = 13,
    DAC_REPEAT_T = 219
};

/* Code path of a DAC write: nonzero high/low nibble, first or later zero-nibble repeat. */
enum { PATH_H, PATH_L, PATH_H0F, PATH_L0F, PATH_H0R, PATH_L0R, PATH_NONE };

/* T-states between writes, before the delay loop, by (previous, next) path (EXP-0020). */
static uint32_t dac_period_t(uint8_t prev, uint8_t next, uint8_t delay) {
    uint32_t base;
    if (next == PATH_H0R || next == PATH_L0R) {
        base = DAC_REPEAT_T;
    } else {
        bool prev_low = prev == PATH_L || prev == PATH_L0F || prev == PATH_L0R;
        bool prev_repeat = prev != PATH_H && prev != PATH_L;
        bool next_first_repeat = next == PATH_H0F || next == PATH_L0F;
        if (!prev_low) {
            base = prev_repeat ? (next_first_repeat ? 242u : 218u) : (next_first_repeat ? 218u : 194u);
        } else {
            base = prev_repeat ? (next_first_repeat ? 294u : 266u) : (next_first_repeat ? 266u : 238u);
        }
    }
    return base + DAC_DJNZ_T * (uint32_t)delay;
}

void md_dac_init(md_dac_t *dac) {
    memset(dac, 0, sizeof(*dac));
    dac->prev_path = PATH_NONE;
}

static uint16_t rd16(const uint8_t *z, uint32_t a) {
    return (uint16_t)(z[a] | (z[a + 1u] << 8));
}

/*
 * The first address in the driver's request code ($0030-$00FF) holding
 * `n` bytes of `pattern`, where `care` is nonzero; -1 if none.
 */
static int find_code(const uint8_t *zram, const uint8_t *pattern, const uint8_t *care, unsigned n) {
    for (unsigned a = 0x0030u; a + n <= 0x0100u; a++) {
        unsigned i = 0u;
        while (i < n && (care[i] == 0u || zram[a + i] == pattern[i])) {
            i++;
        }
        if (i == n) {
            return (int)a;
        }
    }
    return -1;
}

enum { LOOKUP_PLAY, LOOKUP_STOP, LOOKUP_UNREADABLE };

static int lookup(const uint8_t zram[MD_DAC_ZRAM_SIZE], const uint8_t *rom, uint32_t rom_size,
                  uint8_t request, md_dac_play_t *play) {
    memset(play, 0, sizeof(*play));
    play->bank = MD_DAC_LOCAL;
    if (request < DAC_REQUEST_FIRST) {
        return LOOKUP_STOP; /* the driver waits for $81 up */
    }
    /* LD IY,table; CP $05 */
    static const uint8_t k_iy[6] = { 0xFD, 0x21, 0x00, 0x00, 0xFE, 0x05 };
    static const uint8_t k_iy_care[6] = { 1, 1, 0, 0, 1, 1 };
    /* LD HL,($1FFA); LD IX,counts; CP (IX+0): the second game's bank steps */
    static const uint8_t k_ix[10] = { 0x2A, 0xFA, 0x1F, 0xDD, 0x21, 0x00, 0x00, 0xDD, 0xBE, 0x00 };
    static const uint8_t k_ix_care[10] = { 1, 1, 1, 1, 1, 0, 0, 1, 1, 1 };
    const int iy_at = find_code(zram, k_iy, k_iy_care, 6u);
    const int ix_at = find_code(zram, k_ix, k_ix_care, 10u);
    uint16_t table = iy_at >= 0 ? rd16(zram, (uint32_t)iy_at + 2u) : (uint16_t)DAC_TABLE_DEFAULT;
    unsigned a = (unsigned)(request - DAC_REQUEST_FIRST);
    bool relative = false;
    uint16_t window = rd16(zram, DAC_WINDOW_BANK);
    if (a >= DAC_WINDOWED_FIRST) {
        play->pan = true;
        if (a >= DAC_BANKED_FIRST) {
            table = rd16(zram, DAC_BANKED_TABLE);
            a -= DAC_BANKED_FIRST;
            relative = true;
        }
        if (ix_at >= 0) {
            /* Step the window 32 KiB on for each whole bank of samples
             * (ADD HL,$8000; ADC HL,0). */
            const uint16_t counts = rd16(zram, (uint32_t)ix_at + 5u);
            unsigned step = 0u;
            for (;;) {
                const uint8_t c = zram[(counts + step) & (MD_DAC_ZRAM_SIZE - 1u)];
                if (a < c) {
                    break;
                }
                if (++step > DAC_MAX_BANK_STEPS) {
                    return LOOKUP_UNREADABLE;
                }
                const uint32_t t = (uint32_t)window + 0x8000u;
                window = (uint16_t)((t & 0xFFFFu) + (t >> 16));
                a -= c;
            }
        }
    }
    /* The bank register takes A15 from H bit 7 and A16-A23 from L. */
    const uint32_t bank = ((uint32_t)(window & 0xFFu) << 16) | (window & 0x8000u);
    const uint8_t *mapped = (rom != NULL && bank + MD_DAC_BANK_SIZE <= rom_size) ? rom + bank : NULL;
    uint8_t entry[5];
    for (unsigned i = 0; i < 5u; i++) {
        const uint16_t z = (uint16_t)(table + 5u * a + i);
        if (z < 0x4000u) {
            entry[i] = zram[z & (MD_DAC_ZRAM_SIZE - 1u)];
        } else if (z >= MD_DAC_WINDOW && mapped != NULL) {
            entry[i] = mapped[z - MD_DAC_WINDOW];
        } else {
            return LOOKUP_UNREADABLE;
        }
    }
    uint16_t ptr = (uint16_t)(entry[0] | (entry[1] << 8));
    if (relative) {
        ptr = (uint16_t)(ptr + rd16(zram, DAC_BANKED_TABLE));
    }
    play->ptr = ptr;
    play->len = (uint16_t)(entry[2] | (entry[3] << 8));
    play->delay = entry[4];
    /* Zero-length entries stop playback. */
    if (play->len <= 16u) {
        return LOOKUP_STOP;
    }
    const uint32_t end = (uint32_t)ptr + play->len;
    if (end <= MD_DAC_ZRAM_SIZE) {
        play->data = zram;
        play->base = 0u;
        return LOOKUP_PLAY;
    }
    if (ptr >= MD_DAC_WINDOW && end <= 0x10000u && mapped != NULL) {
        play->data = mapped;
        play->base = MD_DAC_WINDOW;
        play->bank = bank;
        return LOOKUP_PLAY;
    }
    return LOOKUP_UNREADABLE;
}

bool md_dac_lookup(const uint8_t zram[MD_DAC_ZRAM_SIZE], const uint8_t *rom, uint32_t rom_size,
                   uint8_t request, md_dac_play_t *play) {
    return lookup(zram, rom, rom_size, request, play) == LOOKUP_PLAY;
}

void md_dac_request(md_dac_t *dac, const uint8_t zram[MD_DAC_ZRAM_SIZE], const uint8_t *rom,
                    uint32_t rom_size, uint8_t request, int64_t now) {
    dac->requests++;
    /* A request takes effect after the byte in progress, then the driver sets up. */
    int64_t start = now;
    if (dac->active && dac->next_mclk > start) {
        start = dac->next_mclk;
    }
    start += (int64_t)DAC_START_T * DAC_MCLK_PER_T;
    dac->active = false;
    dac->has_pending = false;
    md_dac_play_t play;
    const int how = lookup(zram, rom, rom_size, request, &play);
    if (how == LOOKUP_UNREADABLE) {
        dac->unsupported++;
    }
    if (how != LOOKUP_PLAY) {
        return;
    }
    dac->data = play.data;
    dac->base = play.base;
    memcpy(dac->table, play.data + (play.ptr - play.base), sizeof(dac->table));
    dac->delay = play.delay;
    dac->pos = (uint32_t)play.ptr + 16u;
    dac->end = (uint32_t)play.ptr + play.len;
    dac->low_next = false;
    dac->repeat_left = 0u;
    dac->value = 0x80u;
    dac->prev_path = PATH_NONE;
    dac->first = true;
    dac->request = request;
    dac->next_mclk = start;
    dac->active = true;
}

/* Decode the next write's value and path; false at the end of the sample. */
static bool dac_next(md_dac_t *dac, uint8_t *value, uint8_t *path) {
    if (dac->repeat_left != 0u) {
        dac->repeat_left--;
        dac->value = (uint8_t)(dac->value + dac->last_delta);
        *value = dac->value;
        *path = dac->repeat_low ? PATH_L0R : PATH_H0R;
        return true;
    }
    if (dac->pos >= dac->end) {
        return false;
    }
    uint8_t byte = dac->data[dac->pos - dac->base];
    bool low = dac->low_next;
    uint8_t nibble = low ? (uint8_t)(byte & 0x0Fu) : (uint8_t)(byte >> 4);
    dac->low_next = !low;
    if (low) {
        dac->pos++;
    }
    if (nibble != 0u) {
        dac->last_delta = dac->table[nibble];
        dac->value = (uint8_t)(dac->value + dac->last_delta);
        *value = dac->value;
        *path = low ? PATH_L : PATH_H;
        return true;
    }
    uint16_t repeats = dac->table[0] != 0u ? dac->table[0] : 256u;
    dac->repeat_left = (uint16_t)(repeats - 1u);
    dac->repeat_low = low ? 1u : 0u;
    dac->value = (uint8_t)(dac->value + dac->last_delta);
    *value = dac->value;
    *path = low ? PATH_L0F : PATH_H0F;
    return true;
}

size_t md_dac_run(md_dac_t *dac, int64_t until, md_dac_write_t *out, size_t cap) {
    size_t n = 0u;
    while (dac->active && n < cap) {
        if (!dac->has_pending) {
            if (!dac_next(dac, &dac->pending_value, &dac->pending_path)) {
                dac->active = false;
                break;
            }
            if (!dac->first) {
                dac->next_mclk += (int64_t)dac_period_t(dac->prev_path, dac->pending_path,
                                                        dac->delay) * DAC_MCLK_PER_T;
            }
            dac->has_pending = true;
        }
        if (dac->next_mclk >= until) {
            break;
        }
        out[n].value = dac->pending_value;
        out[n].request = dac->first ? dac->request : 0u;
        out[n].mclk = dac->next_mclk;
        n++;
        dac->writes++;
        dac->prev_path = dac->pending_path;
        dac->first = false;
        dac->has_pending = false;
    }
    return n;
}
