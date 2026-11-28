/*
 * The $1FF6 timeline (EXP-0061) against md_dac_ref.c, the model that walks
 * the voice one write at a time up to every read: long random runs of
 * requests, reads, bus holds, md_dac_run calls, Z80 resets and Z80 RAM
 * writes, with times aimed at the reference's next write and flag change.
 * The flag state must be the same after every step. The samples cover the
 * skipped plays and their checkpoints, the plays that learn a span (more
 * samples than spans, one sample at several delays and lengths) and the
 * plays from Z80 RAM, which the 68000 may write over while they play.
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "md_dac.h"

void ref_md_dac_init(md_dac_t *dac);
void ref_md_dac_request(md_dac_t *dac, const uint8_t zram[MD_DAC_ZRAM_SIZE], const uint8_t *rom,
                        uint32_t rom_size, uint8_t request, int64_t now);
size_t ref_md_dac_run(md_dac_t *dac, int64_t until, md_dac_write_t *out, size_t cap);
uint8_t ref_md_dac_flag(md_dac_t *dac, int64_t now);
void ref_md_dac_flag_reset(md_dac_t *dac);
void ref_md_dac_bus(md_dac_t *dac, bool held, int64_t now);

static uint8_t zram[MD_DAC_ZRAM_SIZE];
static uint8_t rom[0x10000];
static uint64_t rng_state;

static uint32_t rnd(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return (uint32_t)(rng_state >> 32);
}

static uint32_t below(uint32_t n) {
    return rnd() % n;
}

static void put16(uint8_t *at, uint16_t v) {
    at[0] = (uint8_t)v;
    at[1] = (uint8_t)(v >> 8);
}

static void put_entry(uint8_t *e, uint16_t ptr, uint16_t len, uint8_t delay) {
    put16(e, ptr);
    put16(e + 2u, len);
    e[4] = delay;
}

/* A sample at `p`: a delta table whose repeat count is mostly small, then data
 * with about one nibble in eight zero. */
static void put_sample(uint8_t *p, uint16_t len) {
    for (unsigned i = 0; i < 16u; i++) {
        p[i] = (uint8_t)rnd();
    }
    p[0] = below(16u) == 0u ? 0u : (uint8_t)(1u + below(6u));
    for (unsigned i = 16u; i < len; i++) {
        uint8_t hi = (uint8_t)below(16u);
        uint8_t lo = (uint8_t)below(16u);
        if (below(8u) != 0u && hi == 0u) {
            hi = 1u;
        }
        if (below(8u) != 0u && lo == 0u) {
            lo = 7u;
        }
        p[i] = (uint8_t)(hi << 4 | lo);
    }
}

/*
 * The first game's layout (no driver code, so the table at $019B): $81-$84
 * and $86-$87 in Z80 RAM, $85 empty, $88-$89 in the ROM window through the
 * local table, and 40 banked entries ($8A-$B1) at ($1FF8) = $8000 in the
 * window at $008000, pointers relative to $8000: most in ROM, some sharing
 * a sample with another length or delay, some empty, some out of reach.
 * Window $000000 holds random bytes, so its entries are whatever they read.
 */
static void build_layout(void) {
    for (size_t i = 0; i < sizeof(rom); i++) {
        rom[i] = (uint8_t)rnd();
    }
    memset(zram, 0, sizeof(zram));
    put16(zram + 0x1FF8u, 0x8000u);
    put16(zram + 0x1FFAu, 0x8000u);
    uint16_t zp = 0x0400u;
    for (unsigned i = 0; i < 9u; i++) {
        uint8_t *e = zram + 0x019Bu + 5u * i;
        const uint16_t len = (uint16_t)(17u + below(120u));
        const uint8_t delay = (uint8_t)below(8u);
        if (i == 4u) {
            put_entry(e, 0x0400u, 0u, 1u);
        } else if (i < 7u) {
            put_entry(e, zp, len, delay);
            put_sample(zram + zp, len);
            zp = (uint16_t)(zp + len);
        } else {
            const uint16_t at = (uint16_t)(0xF000u + (i - 7u) * 0x400u);
            put_entry(e, at, len, delay);
            put_sample(rom + at, len);
        }
    }
    uint16_t at = 0x0400u; /* relative to $8000: ROM offset $8400 up */
    for (unsigned i = 0; i < 40u; i++) {
        uint8_t *e = rom + 0x8000u + 5u * i;
        const unsigned kind = below(10u);
        if (kind == 0u) {
            put_entry(e, 0x0400u, (uint16_t)below(17u), 2u); /* zero length */
        } else if (kind == 1u) {
            put_entry(e, 0x7FF0u, 0x100u, 2u); /* past $10000: out of reach */
        } else if (kind == 2u && i > 0u) {
            /* The previous entry's sample, another delay or a shorter length. */
            const uint8_t *p = e - 5u;
            const uint16_t plen = (uint16_t)(p[2] | p[3] << 8);
            const uint16_t len = plen > 40u && below(2u) ? (uint16_t)(plen - 7u) : plen;
            put_entry(e, (uint16_t)(p[0] | p[1] << 8), len, (uint8_t)below(12u));
        } else {
            const uint16_t len = (uint16_t)(17u + below(below(4u) == 0u ? 1500u : 300u));
            if (at + len > 0x7000u) {
                at = 0x0400u;
            }
            put_entry(e, at, len, (uint8_t)below(12u));
            put_sample(rom + 0x8000u + at, len);
            at = (uint16_t)(at + len);
        }
    }
}

static uint8_t random_request(void) {
    const unsigned r = below(20u);
    if (r == 0u) {
        return (uint8_t)below(0x81u); /* stop: $00-$80 */
    }
    if (r < 4u) {
        return (uint8_t)(0x81u + below(9u)); /* local table */
    }
    if (r == 4u) {
        return (uint8_t)(0x81u + below(0x7Fu)); /* anything up to $FF */
    }
    return (uint8_t)(0x8Au + below(40u));
}

static int64_t random_step(void) {
    const unsigned r = below(20u);
    if (r < 5u) {
        return 0;
    }
    if (r < 10u) {
        return 1 + below(64u);
    }
    if (r < 16u) {
        return 1 + below(60000u);
    }
    if (r < 19u) {
        return 1 + below(1000000u);
    }
    return 1 + below(20000000u);
}

static void same_state(const md_dac_t *a, const md_dac_t *b, unsigned long step) {
    if (a->flag != b->flag || a->flag_next != b->flag_next || a->flag_at != b->flag_at ||
        a->flag_pending != b->flag_pending || a->flag_live != b->flag_live ||
        a->held != b->held || a->held_at != b->held_at ||
        a->voice.active != b->voice.active || a->queued != b->queued ||
        a->writes != b->writes || a->requests != b->requests ||
        a->unsupported != b->unsupported) {
        fprintf(stderr, "step %lu: flag %u/%u next %u/%u at %lld/%lld pending %d/%d voice %d/%d\n",
                step, a->flag, b->flag, a->flag_next, b->flag_next, (long long)a->flag_at,
                (long long)b->flag_at, a->flag_pending, b->flag_pending, a->voice.active,
                b->voice.active);
        assert(0);
    }
}

typedef struct {
    unsigned long reads, requests, holds, ends;
} tally_t;

static void run_seed(uint64_t seed, unsigned long steps, tally_t *tally) {
    static md_dac_t dac, ref;
    static md_dac_write_t w1[256], w2[256];
    rng_state = seed;
    build_layout();
    md_dac_init(&dac);
    ref_md_dac_init(&ref);
    int64_t t = 0;
    bool was_active = false;
    for (unsigned long step = 0; step < steps; step++) {
        const unsigned op = below(100u);
        /* Aim at the reference's next write or flag change now and then. */
        const unsigned aim = below(8u);
        if (aim == 0u && ref.voice.active && ref.voice.has_pending) {
            const int64_t at = ref.voice.next_mclk + (int64_t)below(3u) - 1;
            t = at > t ? at : t;
        } else if (aim == 1u && ref.flag_pending) {
            const int64_t at = ref.flag_at + (int64_t)below(3u) - 1;
            t = at > t ? at : t;
        } else {
            t += random_step();
        }
        if (op < 45u) {
            const uint8_t f1 = md_dac_flag(&dac, t);
            const uint8_t f2 = ref_md_dac_flag(&ref, t);
            assert(f1 == f2);
            tally->reads++;
        } else if (op < 70u) {
            /* Take or release; now and then the same again, which does nothing. */
            const bool held = below(10u) == 0u ? dac.held : !dac.held;
            md_dac_bus(&dac, held, t);
            ref_md_dac_bus(&ref, held, t);
            tally->holds += held;
        } else if (op < 85u) {
            const uint8_t req = random_request();
            md_dac_request(&dac, zram, rom, sizeof(rom), req, t);
            ref_md_dac_request(&ref, zram, rom, sizeof(rom), req, t);
            tally->requests++;
        } else if (op < 97u) {
            const size_t cap = 1u + below(256u);
            const size_t n1 = md_dac_run(&dac, t, w1, cap);
            const size_t n2 = ref_md_dac_run(&ref, t, w2, cap);
            assert(n1 == n2);
            for (size_t i = 0; i < n1; i++) {
                assert(w1[i].value == w2[i].value && w1[i].request == w2[i].request &&
                       w1[i].mclk == w2[i].mclk);
            }
        } else if (op < 98u) {
            md_dac_flag_reset(&dac);
            ref_md_dac_flag_reset(&ref);
        } else if (op < 99u) {
            /* The 68000 writes over a Z80 RAM sample, maybe under a play. */
            zram[0x0410u + below(0x100u)] = (uint8_t)rnd();
        } else {
            put16(zram + 0x1FFAu, below(2u) ? 0x8000u : 0x0000u);
        }
        same_state(&dac, &ref, step);
        if (was_active && !ref.voice.active && dac.voice_skip) {
            tally->ends++;
        }
        was_active = ref.voice.active;
    }
}

int main(void) {
    tally_t tally = { 0, 0, 0, 0 };
    for (uint64_t seed = 1; seed <= 8u; seed++) {
        run_seed(seed * UINT64_C(0x9E3779B97F4A7C15), 150000ul, &tally);
    }
    /* The runs reached what they were meant to. */
    assert(tally.reads > 400000ul && tally.holds > 100000ul && tally.ends > 20000ul);
    printf("reads=%lu requests=%lu holds=%lu voice ends=%lu\n", tally.reads, tally.requests,
           tally.holds, tally.ends);
    return 0;
}
