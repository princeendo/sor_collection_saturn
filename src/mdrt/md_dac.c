#include "md_dac.h"

#include <string.h>

/* Sample table, delta table and request range of the World cartridge driver. */
enum {
    DAC_TABLE_BASE = 0x019B,
    DAC_REQUEST_FIRST = 0x81,
    DAC_LOCAL_SAMPLES = 9,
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

bool md_dac_sample(const uint8_t zram[MD_DAC_ZRAM_SIZE], uint8_t request, uint16_t *ptr,
                   uint16_t *len, uint8_t *delay) {
    if (request < DAC_REQUEST_FIRST || request >= DAC_REQUEST_FIRST + DAC_LOCAL_SAMPLES) {
        return false;
    }
    uint32_t entry = DAC_TABLE_BASE + 5u * (uint32_t)(request - DAC_REQUEST_FIRST);
    *ptr = (uint16_t)(zram[entry] | (zram[entry + 1u] << 8));
    *len = (uint16_t)(zram[entry + 2u] | (zram[entry + 3u] << 8));
    *delay = zram[entry + 4u];
    /* Zero-length entries stop playback. */
    return *len > 16u && (uint32_t)*ptr + *len <= MD_DAC_ZRAM_SIZE;
}

void md_dac_request(md_dac_t *dac, const uint8_t zram[MD_DAC_ZRAM_SIZE], uint8_t request,
                    int64_t now) {
    dac->requests++;
    /* A request takes effect after the byte in progress, then the driver sets up. */
    int64_t start = now;
    if (dac->active && dac->next_mclk > start) {
        start = dac->next_mclk;
    }
    start += (int64_t)DAC_START_T * DAC_MCLK_PER_T;
    dac->active = false;
    dac->has_pending = false;
    if (request < DAC_REQUEST_FIRST || request >= DAC_REQUEST_FIRST + DAC_LOCAL_SAMPLES) {
        dac->unsupported++;
        return;
    }
    uint16_t ptr;
    uint16_t len;
    uint8_t delay;
    if (!md_dac_sample(zram, request, &ptr, &len, &delay)) {
        return;
    }
    memcpy(dac->table, zram + ptr, sizeof(dac->table));
    dac->delay = delay;
    dac->pos = (uint16_t)(ptr + 16u);
    dac->end = (uint16_t)(ptr + len);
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
static bool dac_next(md_dac_t *dac, const uint8_t zram[MD_DAC_ZRAM_SIZE], uint8_t *value,
                     uint8_t *path) {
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
    uint8_t byte = zram[dac->pos];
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

size_t md_dac_run(md_dac_t *dac, const uint8_t zram[MD_DAC_ZRAM_SIZE], int64_t until,
                  md_dac_write_t *out, size_t cap) {
    size_t n = 0u;
    while (dac->active && n < cap) {
        if (!dac->has_pending) {
            if (!dac_next(dac, zram, &dac->pending_value, &dac->pending_path)) {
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
