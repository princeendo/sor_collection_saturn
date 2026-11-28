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
    DAC_REPEAT_T = 219,
    /*
     * Extra T-states per write of a sample read from the ROM window, as the
     * reference core counts them (EXP-0061): a write that reads a new
     * nibble, and a zero-nibble repeat.
     */
    DAC_WINDOW_WAIT_T = 6,
    DAC_WINDOW_REPEAT_WAIT_T = 3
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
    dac->out.prev_path = PATH_NONE;
    dac->voice.prev_path = PATH_NONE;
    dac->voice.window_waits = true;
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

/* Set a cursor at a sample's start: its first write at `start`. */
static void cursor_start(md_dac_cursor_t *c, const md_dac_play_t *play, uint8_t request,
                         int64_t start) {
    c->data = play->data;
    c->base = play->base;
    memcpy(c->table, play->data + (play->ptr - play->base), sizeof(c->table));
    c->delay = play->delay;
    c->pos = (uint32_t)play->ptr + 16u;
    c->end = (uint32_t)play->ptr + play->len;
    c->low_next = false;
    c->repeat_left = 0u;
    c->value = 0x80u;
    c->prev_path = PATH_NONE;
    c->first = true;
    c->request = request;
    c->next_mclk = start;
    c->has_pending = false;
    c->active = true;
}

/*
 * The time after a sample's last DAC write at which the driver writes 0 to
 * $1FF6 (EXP-0061): from the write (`LD (HL),C` at $0174) through the delay
 * loop, the abort test and the end of the byte loop to `LD (HL),A` at
 * $018F, 101 T-states plus 13 per delay count.
 */
enum { DAC_END_T = 101, DAC_FLAG_FIRST = 5 };

static void flag_settle(md_dac_t *dac, int64_t now) {
    if (dac->flag_pending && dac->flag_at <= now) {
        dac->flag = dac->flag_next;
        dac->flag_pending = false;
    }
}

static bool cursor_peek(md_dac_cursor_t *c);
static void cursor_take(md_dac_cursor_t *c);

/* The voice's last write was at `last`: the driver clears $1FF6 after it. */
static void flag_end(md_dac_t *dac, int64_t last) {
    dac->flag_next = 0u;
    dac->flag_at = last +
        (int64_t)(DAC_END_T + DAC_DJNZ_T * (uint32_t)dac->voice.delay) * DAC_MCLK_PER_T;
    dac->flag_pending = true;
}

/*
 * A cartridge sample's walk, kept in `spans` from its first play that ends
 * by itself (`voice_learn`), whose walk then goes on at every read as for
 * a sample in Z80 RAM. A write's time is the one before's plus its period,
 * and a period is a number of T-states that depends on the two writes'
 * paths, plus 13 per delay count; so a span holds the walk at delay 0, and
 * a play at delay d adds 13 * d T-states for each write after the first.
 * Its checkpoints hold the walk where data byte `stride * (i + 1)` is
 * next: the writes taken (the last one's path in the top bits) and the
 * last one's time after the first write.
 */
enum { CHECK_PATH_SHIFT = 29 };

/* Master clocks a delay count adds to each write period. */
static int64_t delay_mclk(uint8_t delay) {
    return (int64_t)(DAC_DJNZ_T * DAC_MCLK_PER_T) * delay;
}

/*
 * A learning play took a write. Its time is `voice_first` plus its time in
 * the walk: every bus hold before the walk took it moved both on.
 */
static void learn_take(md_dac_t *dac) {
    const md_dac_cursor_t *c = &dac->voice;
    md_dac_span_t *s = &dac->learn;
    const uint32_t taken = ++dac->learn_taken;
    if (c->pos == dac->learn_mark && !c->low_next && c->repeat_left == 0u) {
        const int64_t mclk = c->last_mclk - dac->voice_first - delay_mclk(c->delay) * (taken - 1u);
        /* Once a time or count is too large, so are all later ones. */
        if (s->checks < MD_DAC_CHECKS && mclk <= (int64_t)UINT32_MAX &&
            taken < (UINT32_C(1) << CHECK_PATH_SHIFT)) {
            s->check[s->checks].mclk = (uint32_t)mclk;
            s->check[s->checks].taken = taken | (uint32_t)c->prev_path << CHECK_PATH_SHIFT;
            s->checks++;
        }
        dac->learn_mark += s->stride;
    }
}

/* A learning play ended by itself: its sample's span takes the next slot. */
static void learn_end(md_dac_t *dac) {
    const md_dac_cursor_t *c = &dac->voice;
    md_dac_span_t *s = &dac->learn;
    s->writes = dac->learn_taken;
    s->last = c->last_mclk - dac->voice_first - delay_mclk(c->delay) * (s->writes - 1u);
    dac->spans[dac->span_next] = *s;
    dac->span_next = (uint8_t)((dac->span_next + 1u) % MD_DAC_SPANS);
    dac->voice_learn = false;
}

/*
 * Bring the $1FF6 timeline up to `now`. A play whose sample has a span
 * (`voice_skip`) ends at the first call after its last write, as the walk
 * would find it: every write before `now` is taken, and the end found, in
 * one step. Its cursor stays behind until flag_request needs it.
 */
static void flag_sync(md_dac_t *dac, int64_t now) {
    flag_settle(dac, now);
    md_dac_cursor_t *c = &dac->voice;
    if (c->active && dac->voice_skip) {
        if (dac->voice_last < now) {
            c->active = false;
            flag_end(dac, dac->voice_last);
        }
    } else {
        while (c->active) {
            if (!cursor_peek(c)) {
                if (dac->voice_learn) {
                    learn_end(dac);
                }
                flag_end(dac, c->last_mclk);
                break;
            }
            if (c->next_mclk >= now) {
                break;
            }
            cursor_take(c);
            if (dac->voice_learn) {
                learn_take(dac);
            }
        }
    }
    flag_settle(dac, now);
}

/*
 * A play just started on `voice`. One from the cartridge skips its walk if
 * its sample has a span, or learns one; Z80 RAM may change under a play,
 * so a play from there walks.
 */
static void voice_begin(md_dac_t *dac, const md_dac_play_t *play) {
    md_dac_cursor_t *c = &dac->voice;
    dac->voice_skip = false;
    dac->voice_learn = false;
    dac->voice_first = c->next_mclk;
    if (c->base != MD_DAC_WINDOW) {
        return;
    }
    const uint8_t *at = play->data + (play->ptr - play->base);
    for (unsigned i = 0; i < MD_DAC_SPANS; i++) {
        const md_dac_span_t *s = &dac->spans[i];
        if (s->at == at && s->len == play->len) {
            dac->voice_skip = true;
            dac->voice_span = (uint8_t)i;
            dac->voice_last = c->next_mclk + s->last + delay_mclk(c->delay) * (s->writes - 1u);
            return;
        }
    }
    md_dac_span_t *s = &dac->learn;
    s->at = at;
    s->len = play->len;
    s->stride = (uint16_t)((play->len - 16u) / (MD_DAC_CHECKS + 1u) + 1u);
    s->checks = 0u;
    dac->learn_taken = 0u;
    dac->learn_mark = c->pos + s->stride;
    dac->voice_learn = true;
}

/*
 * Walk a cartridge play's cursor to its write in progress at `now`, which
 * is not past its last: from the last checkpoint whose write before it
 * came before `now`, if the cursor is not already beyond it. The cursor's
 * writes all moved on with the bus holds since the play started (in a walk
 * at every read, those before a hold did not, but they come before `now`
 * either way), so they are at `voice_first` plus their time in the walk.
 * The walk leaves the cursor's values aside: only their times count here.
 */
static void voice_seek(md_dac_t *dac, int64_t now) {
    md_dac_cursor_t *c = &dac->voice;
    const md_dac_span_t *s = &dac->spans[dac->voice_span];
    const uint32_t data = c->end - s->len + 16u;
    for (unsigned i = s->checks; i != 0u; i--) {
        if (data + i * s->stride <= c->pos) {
            break;
        }
        const md_dac_check_t *k = &s->check[i - 1u];
        const uint32_t taken = k->taken & ((UINT32_C(1) << CHECK_PATH_SHIFT) - 1u);
        const int64_t last = dac->voice_first + k->mclk + delay_mclk(c->delay) * (taken - 1u);
        if (last < now) {
            c->pos = data + i * s->stride;
            c->low_next = false;
            c->repeat_left = 0u;
            c->prev_path = (uint8_t)(k->taken >> CHECK_PATH_SHIFT);
            c->first = false;
            c->has_pending = false;
            c->next_mclk = last;
            c->last_mclk = last;
            break;
        }
    }
    while (cursor_peek(c) && c->next_mclk < now) {
        cursor_take(c);
    }
}

/* The Z80's time: it stands still while the 68000 holds its bus. */
static int64_t z80_now(const md_dac_t *dac, int64_t now) {
    return dac->held ? dac->held_at : now;
}

uint8_t md_dac_flag(md_dac_t *dac, int64_t now) {
    flag_sync(dac, z80_now(dac, now));
    return dac->flag;
}

void md_dac_flag_reset(md_dac_t *dac) {
    dac->flag_live = false;
    dac->flag_pending = false;
    dac->voice.active = false;
}

void md_dac_bus(md_dac_t *dac, bool held, int64_t now) {
    if (held == dac->held) {
        return;
    }
    if (held) {
        flag_sync(dac, now);
        dac->held_at = now;
        dac->held = true;
        return;
    }
    /* Everything still to come waits as long as the bus was held. */
    const int64_t wait = now - dac->held_at;
    dac->held = false;
    if (wait <= 0) {
        return;
    }
    if (dac->flag_pending) {
        dac->flag_at += wait;
    }
    if (dac->voice.active) {
        dac->voice.next_mclk += wait;
        dac->voice_first += wait;
        dac->voice_last += wait;
    }
}

/*
 * The request on the $1FF6 timeline. The driver picks a request up when it
 * is idle, or after the byte in progress, or after it has ended a sample;
 * the timeline follows only the plays that set $1FF6, so a request during
 * one of the others counts as picked up at once (at most one write period
 * early). An entry the model cannot read counts as one that does not set
 * $1FF6, so that it cannot hold back the music's samples.
 */
static void flag_request(md_dac_t *dac, uint8_t request, int how, const md_dac_play_t *play,
                         int64_t now) {
    flag_sync(dac, now);
    md_dac_cursor_t *c = &dac->voice;
    if (request < DAC_REQUEST_FIRST) {
        /* The driver stops after the byte in progress and waits; $1FF6 stays. */
        c->active = false;
        return;
    }
    int64_t pick = now;
    if (dac->flag_pending && dac->flag_at > now) {
        pick = dac->flag_at;
    } else if (c->active) {
        if (dac->voice_skip) {
            voice_seek(dac, now);
        }
        if (c->has_pending && c->next_mclk > now) {
            pick = c->next_mclk;
        }
    }
    const unsigned index = (unsigned)(request - DAC_REQUEST_FIRST);
    const bool sets = index >= DAC_FLAG_FIRST && how != LOOKUP_UNREADABLE;
    dac->flag_live = true;
    dac->flag_next = sets ? (uint8_t)index : 0u;
    dac->flag_at = pick;
    dac->flag_pending = true;
    c->active = false;
    if (sets && how == LOOKUP_PLAY) {
        cursor_start(c, play, request, pick + (int64_t)DAC_START_T * DAC_MCLK_PER_T);
        voice_begin(dac, play);
    }
}

/* The oldest queued request takes effect for md_dac_run's writes. */
static void out_switch(md_dac_t *dac) {
    md_dac_cursor_t *c = &dac->out;
    const md_dac_queued_t *q = &dac->queue[0];
    /* A request takes effect after the byte in progress, then the driver sets up. */
    int64_t start = q->at;
    if (c->active && c->next_mclk > start) {
        start = c->next_mclk;
    }
    start += (int64_t)DAC_START_T * DAC_MCLK_PER_T;
    c->active = false;
    c->has_pending = false;
    if (q->plays) {
        cursor_start(c, &q->play, q->request, start);
    }
    dac->queued--;
    memmove(&dac->queue[0], &dac->queue[1], dac->queued * sizeof(dac->queue[0]));
}

void md_dac_request(md_dac_t *dac, const uint8_t zram[MD_DAC_ZRAM_SIZE], const uint8_t *rom,
                    uint32_t rom_size, uint8_t request, int64_t now) {
    dac->requests++;
    md_dac_queued_t *q;
    if (dac->queued == MD_DAC_QUEUE) {
        out_switch(dac);
    }
    q = &dac->queue[dac->queued++];
    const int how = lookup(zram, rom, rom_size, request, &q->play);
    flag_request(dac, request, how, &q->play, z80_now(dac, now));
    if (how == LOOKUP_UNREADABLE) {
        dac->unsupported++;
    }
    q->at = now;
    q->request = request;
    q->plays = how == LOOKUP_PLAY;
}

/* Decode the next write's value and path; false at the end of the sample. */
static bool dac_next(md_dac_cursor_t *c, uint8_t *value, uint8_t *path) {
    if (c->repeat_left != 0u) {
        c->repeat_left--;
        c->value = (uint8_t)(c->value + c->last_delta);
        *value = c->value;
        *path = c->repeat_low ? PATH_L0R : PATH_H0R;
        return true;
    }
    if (c->pos >= c->end) {
        return false;
    }
    uint8_t byte = c->data[c->pos - c->base];
    bool low = c->low_next;
    uint8_t nibble = low ? (uint8_t)(byte & 0x0Fu) : (uint8_t)(byte >> 4);
    c->low_next = !low;
    if (low) {
        c->pos++;
    }
    if (nibble != 0u) {
        c->last_delta = c->table[nibble];
        c->value = (uint8_t)(c->value + c->last_delta);
        *value = c->value;
        *path = low ? PATH_L : PATH_H;
        return true;
    }
    uint16_t repeats = c->table[0] != 0u ? c->table[0] : 256u;
    c->repeat_left = (uint16_t)(repeats - 1u);
    c->repeat_low = low ? 1u : 0u;
    c->value = (uint8_t)(c->value + c->last_delta);
    *value = c->value;
    *path = low ? PATH_L0F : PATH_H0F;
    return true;
}

/* Decode the next write and its time if not yet done; false (and inactive) at the end. */
static bool cursor_peek(md_dac_cursor_t *c) {
    if (c->has_pending) {
        return true;
    }
    if (!dac_next(c, &c->pending_value, &c->pending_path)) {
        c->active = false;
        return false;
    }
    if (!c->first) {
        uint32_t t = dac_period_t(c->prev_path, c->pending_path, c->delay);
        if (c->window_waits && c->base == MD_DAC_WINDOW) {
            const bool repeat = c->pending_path == PATH_H0R || c->pending_path == PATH_L0R;
            t += repeat ? DAC_WINDOW_REPEAT_WAIT_T : DAC_WINDOW_WAIT_T;
        }
        c->next_mclk += (int64_t)t * DAC_MCLK_PER_T;
    }
    c->has_pending = true;
    return true;
}

/* The pending write has happened. */
static void cursor_take(md_dac_cursor_t *c) {
    c->last_mclk = c->next_mclk;
    c->prev_path = c->pending_path;
    c->first = false;
    c->has_pending = false;
}

size_t md_dac_run(md_dac_t *dac, int64_t until, md_dac_write_t *out, size_t cap) {
    md_dac_cursor_t *c = &dac->out;
    size_t n = 0u;
    while (n < cap) {
        /* The next request cuts the play once its writes before it are out. */
        if (dac->queued != 0u && dac->queue[0].at < until &&
            (!c->active || !cursor_peek(c) || c->next_mclk >= dac->queue[0].at)) {
            out_switch(dac);
            continue;
        }
        if (!c->active || !cursor_peek(c) || c->next_mclk >= until) {
            break;
        }
        out[n].value = c->pending_value;
        out[n].request = c->first ? c->request : 0u;
        out[n].mclk = c->next_mclk;
        n++;
        dac->writes++;
        cursor_take(c);
    }
    return n;
}
