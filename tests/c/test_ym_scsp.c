#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "m68k.h"
#include "md_dac.h"
#include "ym_scsp.h"

/* Recording backend: the SCSP register file and sound RAM as plain arrays. */
static uint16_t g_regs[0x800];
static uint8_t g_ram[0x80000] __attribute__((aligned(4)));
static unsigned g_waits;
/* SCSP samples since the DAC started. */
static uint32_t g_scsp_samples;
static unsigned g_key_executes;

/* The sequencer's layout in sound RAM (tools/audio/scsp_seq68k.py). */
enum {
    SEQ_CONTROL = 0x0F00, SEQ_QUEUE = 0x11000, SEQ_ENTRIES = 1024,
    DAC_RING = 0x16000, DAC_QUEUE = 0x13000, DAC_ENTRIES = 256, MIRROR = 0x14000,
    DAC_WRITE = SEQ_CONTROL + 8, DAC_READ = SEQ_CONTROL + 10, STATE = 0x0F40,
};
/* The DAC player's state (word offsets from STATE). */
enum {
    S_ACTIVE = 0, S_POS = 2, S_NEXT = 4, S_REPEAT = 6, S_VALUE = 8, S_DELTA = 10,
    S_PATH = 12, S_FIRST = 14, S_FILLED = 16, S_HELD = 18, S_PTR = 20, S_TIME = 24,
    S_END = 28, S_PERIODS = 32, S_LUT = 64, S_BASE = 120, S_SIZE = 124,
};

static void rec_reg16(void *ctx, uint32_t offset, uint16_t value)
{
    (void)ctx;
    assert(offset < sizeof(g_regs));
    g_regs[offset >> 1] = value;
    if (offset < 0x400u && (offset & 0x1Fu) == 0u && (value & 0x1000u) != 0u) {
        g_key_executes++;
    }
}

static uint16_t be16(uint32_t offset)
{
    return (uint16_t)((g_ram[offset] << 8) | g_ram[offset + 1u]);
}

static void put_be16(uint32_t offset, uint16_t value)
{
    g_ram[offset] = (uint8_t)(value >> 8);
    g_ram[offset + 1u] = (uint8_t)value;
}

static uint16_t rec_ram_read16(void *ctx, uint32_t offset)
{
    (void)ctx;
    assert(offset + 1u < sizeof(g_ram));
    return be16(offset);
}

static void rec_ram8(void *ctx, uint32_t offset, uint8_t value)
{
    (void)ctx;
    assert(offset < sizeof(g_ram));
    g_ram[offset] = value;
}

static void rec_ram16(void *ctx, uint32_t offset, uint16_t value)
{
    (void)ctx;
    assert(offset + 1u < sizeof(g_ram));
    g_ram[offset] = (uint8_t)(value >> 8);
    g_ram[offset + 1u] = (uint8_t)value;
}

static void rec_wait(void *ctx)
{
    (void)ctx;
    g_waits++;
}

/*
 * A reference of the 68000 DAC sample player in C, on the same sound RAM
 * state, step for step (tools/audio/scsp_seq68k.py; md_dac.c's model).
 */
static uint16_t stw(unsigned o) { return be16(STATE + o); }
static void stw_set(unsigned o, uint16_t v) { put_be16(STATE + o, v); }
static uint32_t stl(unsigned o) { return ((uint32_t)stw(o) << 16) | stw(o + 2u); }
static void stl_set(unsigned o, uint32_t v)
{
    stw_set(o, (uint16_t)(v >> 16));
    stw_set(o + 2u, (uint16_t)v);
}

static const uint16_t k_base_t[7] = { 219, 242, 218, 194, 294, 266, 238 };
enum { P_H, P_L, P_H0F, P_L0F, P_H0R, P_L0R, P_NONE };
enum { K24 = 206695 };

static unsigned base_index(unsigned prev, unsigned next)
{
    if (next == P_H0R || next == P_L0R) {
        return 0u;
    }
    const bool prev_low = prev == P_L || prev == P_L0F || prev == P_L0R;
    const bool prev_repeat = prev != P_H && prev != P_L;
    const bool first_repeat = next == P_H0F || next == P_L0F;
    if (!prev_low) {
        return prev_repeat ? (first_repeat ? 1u : 2u) : (first_repeat ? 2u : 3u);
    }
    return prev_repeat ? (first_repeat ? 4u : 5u) : (first_repeat ? 5u : 6u);
}

/* Writes the reference emitted: ring sample and value (for test_player_*). */
static uint32_t g_ref_log_count;
static uint16_t g_ref_log_at[65536];
static uint8_t g_ref_log_value[65536];
static uint16_t g_ref_log_play[65536];
static uint16_t g_ref_plays; /* plays started */

static void ref_fill_to(uint16_t target, uint8_t held)
{
    const int16_t n = (int16_t)(uint16_t)(target - stw(S_FILLED));
    if (n <= 0) {
        return;
    }
    const uint16_t at = stw(S_FILLED);
    for (int i = 0; i < n; i++) {
        g_ram[DAC_RING + ((at + (unsigned)i) & 0xFFFu)] = held;
    }
    stw_set(S_FILLED, target);
}

/* Period offset in the state block between paths (NONE: the zero period). */
static unsigned period_at(unsigned prev, unsigned next)
{
    return S_PERIODS + 4u * (prev == P_NONE ? 7u : base_index(prev, next));
}

/* Steps the release resumes at (S_NEXT). */
enum { STEP_H, STEP_HR, STEP_L, STEP_LR };

/* One pass over the DAC queue; false when it is empty. */
static bool ref_dac_pass(void)
{
    const uint16_t read = be16(DAC_READ);
    if (read == be16(DAC_WRITE)) {
        return false;
    }
    const uint32_t e = DAC_QUEUE + 16u * read;
    const uint8_t op = g_ram[e];
    const uint8_t arg = g_ram[e + 1u];
    const uint16_t target = be16(e + 8u);
    const uint32_t time = ((uint32_t)be16(e + 8u) << 16) | be16(e + 10u);
    if (op == 1u) {
        if (stw(S_ACTIVE) != 0u) {
            uint32_t t = stl(S_TIME);
            uint8_t value = (uint8_t)stw(S_VALUE);
            uint8_t held = (uint8_t)stw(S_HELD);
            unsigned prev = stw(S_PATH) / 8u;
            uint16_t pos = stw(S_POS);
            unsigned step = stw(S_NEXT);
            bool emit = true;
            if (stw(S_FIRST) != 0u) {
                stw_set(S_FIRST, 0u);
                prev = P_NONE;
                step = STEP_H;
                emit = false;
            }
            enum { GO, BUDGET, STOP, ENDED } how = GO;
            for (unsigned k = 0; how == GO; emit = true) {
                if (emit) {
                    if ((int32_t)(t - ((uint32_t)target << 16)) >= 0) {
                        how = STOP;
                        break;
                    }
                    ref_fill_to((uint16_t)(t >> 16), held);
                    held = (uint8_t)(value ^ 0x80u);
                    if (g_ref_log_count < 65536u) {
                        g_ref_log_at[g_ref_log_count] = (uint16_t)(t >> 16);
                        g_ref_log_value[g_ref_log_count] = value;
                        g_ref_log_play[g_ref_log_count] = g_ref_plays;
                        g_ref_log_count++;
                    }
                }
                /* Decode the next write. */
                unsigned path;
                unsigned then;
                if ((step == STEP_HR || step == STEP_LR) && stw(S_REPEAT) != 0u) {
                    stw_set(S_REPEAT, (uint16_t)(stw(S_REPEAT) - 1u));
                    path = step == STEP_HR ? P_H0R : P_L0R;
                    then = step;
                } else {
                    const bool high = step == STEP_H || step == STEP_LR;
                    if (high && stl(S_BASE) + pos >= stl(S_END)) {
                        how = ENDED;
                        break;
                    }
                    const uint8_t byte = g_ram[stl(S_BASE) + pos];
                    const uint8_t nibble = high ? (uint8_t)(byte >> 4) : (uint8_t)(byte & 0x0Fu);
                    if (!high) {
                        pos++;
                    }
                    if (nibble != 0u) {
                        stw_set(S_DELTA, g_ram[stl(S_BASE) + stw(S_PTR) + nibble]);
                        path = high ? P_H : P_L;
                        then = high ? STEP_L : STEP_H;
                    } else {
                        unsigned repeats = g_ram[stl(S_BASE) + stw(S_PTR)];
                        if (repeats == 0u) {
                            repeats = 256u;
                        }
                        stw_set(S_REPEAT, (uint16_t)(repeats - 1u));
                        path = high ? P_H0F : P_L0F;
                        then = high ? STEP_HR : STEP_LR;
                    }
                }
                value = (uint8_t)(value + stw(S_DELTA));
                t += stl(period_at(prev, path));
                prev = path;
                step = then;
                if (++k == 32u) {
                    how = BUDGET;
                }
            }
            if (how == ENDED) {
                stw_set(S_ACTIVE, 0u);
            }
            stl_set(S_TIME, t);
            stw_set(S_VALUE, value);
            stw_set(S_HELD, held);
            stw_set(S_PATH, (uint16_t)(prev * 8u));
            stw_set(S_POS, pos);
            if (how != ENDED) {
                stw_set(S_NEXT, (uint16_t)step);
            }
            if (how == BUDGET) {
                return true; /* resumed on the next pass */
            }
        }
        ref_fill_to(target, (uint8_t)stw(S_HELD));
    } else if (op == 2u) {
        uint32_t start = time;
        if (stw(S_ACTIVE) != 0u && (int32_t)(stl(S_TIME) - start) > 0) {
            start = stl(S_TIME);
        }
        start += (1060u * K24) >> 8;
        stw_set(S_ACTIVE, 0u);
        if (arg != 0u) {
            stl_set(S_TIME, start);
            stw_set(S_PTR, be16(e + 2u));
            stw_set(S_POS, (uint16_t)(be16(e + 2u) + 16u));
            const uint32_t base = ((uint32_t)be16(e + 12u) << 16) | be16(e + 14u);
            stl_set(S_BASE, base);
            stl_set(S_END, base + be16(e + 4u));
            stw_set(S_REPEAT, 0u);
            stw_set(S_VALUE, 0x80u);
            stw_set(S_FIRST, 1u);
            const uint32_t delay = be16(e + 6u);
            for (unsigned i = 0; i < 7u; i++) {
                const uint32_t t = k_base_t[i] + 13u * delay;
                stl_set(S_PERIODS + 4u * i, (t * K24) >> 8);
            }
            stl_set(S_PERIODS + 28u, 0u);
            stw_set(S_ACTIVE, 1u);
            g_ref_plays++;
        }
    } else if (op == 3u) {
        const int32_t d = (int32_t)time;
        stl_set(S_TIME, stl(S_TIME) + ((uint32_t)d << 16));
        if (d < 0) {
            stw_set(S_FILLED, (uint16_t)(stw(S_FILLED) + (uint16_t)d));
        }
    } else {
        ref_fill_to(target, (uint8_t)stw(S_HELD));
        stw_set(S_HELD, (uint8_t)(arg ^ 0x80u));
    }
    put_be16(DAC_READ, (uint16_t)((read + 1u) & (DAC_ENTRIES - 1u)));
    return true;
}

/*
 * A reference sequencer in C: publish the time, play every queued DAC
 * entry, then apply the register entries due by `now`, as the 68000 program
 * does (busy-waits count as g_waits).
 */
static void seq_drain(uint32_t now)
{
    while (ref_dac_pass()) {
    }
    put_be16(SEQ_CONTROL + 4u, (uint16_t)now);
    uint16_t read = be16(SEQ_CONTROL + 2u);
    while (read != be16(SEQ_CONTROL)) {
        const uint32_t at = SEQ_QUEUE + 8u * read;
        const uint32_t time = ((uint32_t)be16(at) << 16) | be16(at + 2u);
        if ((int32_t)(time - now) > 0) {
            break;
        }
        if (be16(at + 4u) == 0xFFFFu) {
            g_waits++;
        } else {
            rec_reg16(NULL, be16(at + 4u), be16(at + 6u));
        }
        read = (uint16_t)((read + 1u) & (SEQ_ENTRIES - 1u));
        put_be16(SEQ_CONTROL + 2u, read);
    }
}

/* Z80 RAM with the driver's sample table and three samples: 0x81 (repeats
 * of 256, delay 3), 0x82 (repeats of 4, delay 1, as the game's busiest),
 * 0x83 zero-length; and a ROM bank in the window at ($1FFA) = $008000 with
 * the banked table at ($1FF8) = $8000 (EXP-0054): 0x8A (delay 2) and 0x8B,
 * which ends at the bank's end (Z80 $10000). */
static uint8_t g_zram[MD_DAC_ZRAM_SIZE];
static uint8_t g_rom[0x10000];

/* A table entry at `entry` and its sample at `sample`: delta table, then
 * pseudo-random bytes with some zero nibbles. */
static void make_sample(uint8_t *entry, uint16_t ptr, uint8_t *sample, uint16_t len,
    uint8_t delay, uint8_t repeats, uint32_t *seed)
{
    entry[0] = (uint8_t)ptr;
    entry[1] = (uint8_t)(ptr >> 8);
    entry[2] = (uint8_t)len;
    entry[3] = (uint8_t)(len >> 8);
    entry[4] = delay;
    if (len == 0u) {
        return;
    }
    sample[0] = repeats;
    for (unsigned n = 1; n < 16u; n++) {
        sample[n] = (uint8_t)(n < 8u ? n * 5u : 256u - (n - 7u) * 5u);
    }
    for (unsigned i = 16; i < len; i++) {
        *seed = *seed * 1103515245u + 12345u;
        uint8_t byte = (uint8_t)(*seed >> 16);
        if ((*seed >> 28) == 0u) {
            byte &= 0x0Fu; /* a zero nibble: repeats */
        }
        sample[i] = byte;
    }
}

static void make_zram(void)
{
    memset(g_zram, 0, sizeof(g_zram));
    memset(g_rom, 0, sizeof(g_rom));
    static const struct { uint16_t ptr, len; uint8_t delay, repeats; } k_samples[3] = {
        { 0x0400, 16 + 1200, 3, 0 }, { 0x0A00, 16 + 700, 1, 4 }, { 0x0D00, 0, 0, 0 },
    };
    uint32_t seed = 7u;
    for (unsigned k = 0; k < 3u; k++) {
        make_sample(g_zram + 0x019Bu + 5u * k, k_samples[k].ptr, g_zram + k_samples[k].ptr,
            k_samples[k].len, k_samples[k].delay, k_samples[k].repeats, &seed);
    }
    g_zram[0x1FF8] = 0x00u;
    g_zram[0x1FF9] = 0x80u;
    g_zram[0x1FFA] = 0x00u;
    g_zram[0x1FFB] = 0x80u;
    uint8_t *const bank = g_rom + 0x8000u;
    make_sample(bank, 0x0400u, bank + 0x0400u, 16u + 900u, 2u, 2u, &seed);
    const uint16_t tail = 16u + 400u;
    make_sample(bank + 5u, (uint16_t)(0x8000u - tail), bank + 0x8000u - tail, tail, 1u, 3u, &seed);
}

/* Post a request to the DAC player as the port does (saturn_sound.c). */
static void play(ym_scsp_t *s, uint32_t frame_mclk, uint8_t request)
{
    md_dac_play_t p;
    if (!md_dac_lookup(g_zram, g_rom, sizeof(g_rom), request, &p)) {
        p.len = 0u;
    }
    ym_scsp_dac_play(s, frame_mclk, p.data, p.bank == MD_DAC_LOCAL ? YM_SCSP_DAC_LOCAL : p.bank,
        p.ptr, p.len, p.delay);
}

static uint16_t slot_reg(unsigned slot, unsigned word)
{
    return g_regs[(slot * 0x20u + 2u * word) >> 1];
}

static void ym(ym_scsp_t *s, unsigned part, uint8_t reg, uint8_t value)
{
    ym_scsp_write(s, (uint8_t)(part * 2u), reg);
    ym_scsp_write(s, (uint8_t)(part * 2u + 1u), value);
}

/* SCSP frequency in Hz for OCT/FNS on a loop of `samples`. */
static double scsp_hz(int oct, unsigned fns, unsigned samples)
{
    double ratio = (1024.0 + fns) / 1024.0;
    for (int i = 0; i < oct; i++) ratio *= 2.0;
    for (int i = 0; i > oct; i--) ratio /= 2.0;
    return 44100.0 * ratio / samples;
}

static void test_pitch_matches_ym_frequency(void)
{
    /* A4 on the YM2612: fnum 1,038 (approx.) at block 4. */
    const uint32_t steps[] = { 1038u * 2u * 16u / 4u, 4000u, 25000u, 100000u, 7u };
    for (unsigned i = 0; i < sizeof(steps) / sizeof(steps[0]); i++) {
        int oct;
        unsigned fns;
        ym_scsp_pitch(steps[i], &oct, &fns);
        const double want = steps[i] * 53267.0 / 1048576.0;
        const double got = scsp_hz(oct, fns, 1024u);
        assert(oct >= -8 && oct <= 7 && fns <= 1023u);
        assert(got / want > 0.999 && got / want < 1.001);
    }
    /* Above the top octave the pitch saturates. */
    int oct;
    unsigned fns;
    ym_scsp_pitch(2000000u, &oct, &fns);
    assert(oct == 7 && fns == 1023u);
    ym_scsp_pitch(0u, &oct, &fns);
    assert(oct == -8 && fns == 0u);
}

static void test_rate_conversion(void)
{
    assert(ym_scsp_rate(0u) == 0u);
    assert(ym_scsp_rate(1u) == 1u);
    assert(ym_scsp_rate(63u) == 31u);
    unsigned last = 0u;
    for (unsigned r = 1; r < 64u; r++) {
        const unsigned v = ym_scsp_rate(r);
        assert(v >= last && v <= 31u);
        last = v;
    }
}

static void test_algorithm_feedback_keys_and_dac(void)
{
    static ym_scsp_t s;
    const ym_scsp_io_t io = { rec_reg16, rec_ram_read16, rec_ram8, rec_ram16, rec_wait, NULL, NULL };
    g_scsp_samples = 0u;
    memset(g_regs, 0, sizeof(g_regs));
    memset(g_ram, 0, sizeof(g_ram));
    ym_scsp_init(&s, &io);
    /* The sequencer image starts with its stack and entry vectors. */
    assert(be16(0) == 0u && be16(2) == 0x0E00u && be16(6) == 0x0400u);
    seq_drain(0u);
    assert((slot_reg(24, 0) & 0x0800u) != 0u); /* DAC keyed on at time 0 */
    /* The sine table peaks near full scale at a quarter cycle. */
    const int16_t peak = (int16_t)((g_ram[0x1000 + 2 * 256] << 8) | g_ram[0x1000 + 2 * 256 + 1]);
    assert(peak > 32000);

    /* Channel 1 (index 0): algorithm 4, feedback 6, both outputs. */
    ym(&s, 0, 0xB0, (6u << 3) | 4u);
    ym(&s, 0, 0xB4, 0xC0);
    ym(&s, 0, 0x40, 0x10);       /* O1 TL 16 */
    ym(&s, 0, 0x80, 0x2F);       /* O1 SL 2, RR 15 */
    ym(&s, 0, 0xA4, (4u << 3) | 4u);
    ym(&s, 0, 0xA0, 0x0E);
    ym(&s, 0, 0x28, 0xF0);       /* all operators on */
    g_key_executes = 0u;
    g_scsp_samples += 735u;
    ym_scsp_at(&s, 300u);
    ym_scsp_flush(&s, 889u);
    /* Queued at the first write's time on the DAC ring's timeline, so not
     * applied before it. */
    const uint32_t due = 1800u + (300u * 44100u) / 53267u;
    seq_drain(due - 2u);
    assert((slot_reg(0, 0) & 0x0800u) == 0u);
    seq_drain(due + 1u);

    /* Slots 0, 6, 12, 18 hold O1..O4 of channel 1, all keyed on. */
    for (unsigned op = 0; op < 4u; op++) {
        assert((slot_reg(op * 6u, 0) & 0x0800u) != 0u);
    }
    assert(g_key_executes >= 1u);
    /* O1: feedback 6 -> MDL 10, own previous and earlier outputs. */
    assert(slot_reg(0, 7) == ((10u << 12) | (32u << 6) | 0u));
    /* O2 is modulated by O1 (this sample); O3 by nothing; O4 by O3. */
    assert((slot_reg(6, 7) >> 12) == 13u && ((slot_reg(6, 7) >> 6) & 0x3Fu) == ((0u - 6u) & 0x3Fu));
    assert((slot_reg(12, 7) >> 12) == 0u);
    assert((slot_reg(18, 7) >> 12) == 13u && ((slot_reg(18, 7) >> 6) & 0x3Fu) == ((12u - 18u) & 0x3Fu));
    /* Carriers O2 and O4 send to the mix centred; modulators do not. */
    assert((slot_reg(6, 11) >> 13) != 0u && (slot_reg(18, 11) >> 13) != 0u);
    assert((slot_reg(0, 11) >> 13) == 0u && (slot_reg(12, 11) >> 13) == 0u);
    assert(((slot_reg(18, 11) >> 8) & 0x1Fu) == 0u);
    /* TL doubles; SL 2 -> DL 2; KRS off. */
    assert((slot_reg(0, 6) & 0xFFu) == 32u);
    assert(((slot_reg(0, 5) >> 5) & 0x1Fu) == 2u && ((slot_reg(0, 5) >> 10) & 0xFu) == 0xFu);

    /* A re-trigger in one frame: key-off, a sample's wait, key-on. */
    ym(&s, 0, 0x28, 0x00);
    ym(&s, 0, 0x28, 0xF0);
    g_waits = 0u;
    g_key_executes = 0u;
    g_scsp_samples += 735u;
    ym_scsp_flush(&s, 2u * 889u);
    seq_drain(s.dac_filled);
    assert(g_waits == 1u && g_key_executes == 2u);
    assert((slot_reg(0, 0) & 0x0800u) != 0u);

    /* Key-off only: no wait. */
    ym(&s, 0, 0x28, 0x00);
    g_waits = 0u;
    g_scsp_samples += 735u;
    ym_scsp_flush(&s, 3u * 889u);
    seq_drain(s.dac_filled);
    assert(g_waits == 0u && (slot_reg(0, 0) & 0x0800u) == 0u);

    /* DAC on: channel 6 is muted and the ring holds the samples, offset. */
    ym(&s, 0, 0x2B, 0x80);
    ym_scsp_dac(&s, 3u * 889u + 100u, 0xC0);
    g_scsp_samples += 735u;
    ym_scsp_flush(&s, 4u * 889u);
    seq_drain(s.dac_filled);
    assert((slot_reg(5u + 18u, 11) >> 13) == 0u);
    uint32_t c0 = 0u;
    uint32_t cc0 = 0u;
    for (unsigned i = 0; i < YM_SCSP_DAC_RING; i++) {
        c0 += g_ram[DAC_RING + i] == 0x00u;
        cc0 += g_ram[DAC_RING + i] == 0x40u;
    }
    assert(cc0 > 600u && c0 > 0u);
}

/* The DAC ring's lead over playback stays bounded when frames come slower
 * than SCSP time, faster, or in a burst. */
static void test_dac_lead_is_paced_by_the_sequencer_clock(void)
{
    static ym_scsp_t s;
    /* This test writes the DAC ring through the direct view. */
    const ym_scsp_io_t io = { rec_reg16, rec_ram_read16, rec_ram8, rec_ram16, rec_wait, NULL, g_ram };
    g_scsp_samples = 0u;
    memset(g_ram, 0, sizeof(g_ram));
    ym_scsp_init(&s, &io);
    seq_drain(0u);
    ym(&s, 0, 0x2B, 0x80);
    const uint32_t per_frame[] = { 736u, 734u, 1500u, 100u };
    uint32_t ym_end = 0u;
    for (unsigned phase = 0; phase < 4u; phase++) {
        for (unsigned f = 0; f < 200u; f++) {
            ym_end += 889u;
            g_scsp_samples += per_frame[phase];
            ym_scsp_dac(&s, ym_end - 400u, (uint8_t)(0x80u + f));
            seq_drain(g_scsp_samples);
            ym_scsp_flush(&s, ym_end);
            seq_drain(g_scsp_samples);
            const int32_t lead = (int32_t)(s.dac_filled - g_scsp_samples);
            assert(lead >= 400 - 128 && lead <= 3300 + 32);
            /* Unless a burst pulled the ring back into older samples, the
             * newest sample is the held value just written. */
            if (phase < 3u) {
                const uint32_t last = (s.dac_filled - 1u) & (YM_SCSP_DAC_RING - 1u);
                assert(g_ram[DAC_RING + last] == (uint8_t)f);
            }
        }
    }
}

/* Steady drift between frames and SCSP time is absorbed a few samples at a
 * time, with no jumps, and the lead settles near its target. */
static void test_dac_drift_is_steered_gradually(void)
{
    static ym_scsp_t s;
    const ym_scsp_io_t io = { rec_reg16, rec_ram_read16, rec_ram8, rec_ram16, rec_wait, NULL, g_ram };
    memset(g_ram, 0, sizeof(g_ram));
    ym_scsp_init(&s, &io);
    seq_drain(0u);
    const uint32_t per_frame[] = { 737u, 734u };
    uint32_t ym_end = 0u;
    uint32_t now = 0u;
    for (unsigned phase = 0; phase < 2u; phase++) {
        for (unsigned f = 0; f < 3000u; f++) {
            ym_end += 889u;
            /* Each frame's emulation ends at a different point. */
            now += per_frame[phase];
            const uint32_t jitter = (f * 7919u) % 300u;
            const int32_t before = s.dac_shift;
            seq_drain(now + jitter);
            ym_scsp_flush(&s, ym_end);
            const int32_t step = s.dac_shift - before;
            assert(step >= -8 && step <= 8);
        }
        const int32_t lead = (int32_t)(s.dac_filled - now);
        assert(lead > 1800 - 400 && lead < 1800 + 400);
    }
}

/* A request schedule (frame, master clocks into it, request) with plays
 * cut short by later requests, a stop, a request with an empty banked
 * entry, and banked samples (one ending at its bank's end). */
static const struct { unsigned frame; uint32_t mclk; uint8_t request; } k_plays[] = {
    { 2, 100000, 0x81 }, { 8, 300000, 0x82 }, { 11, 50000, 0x83 }, { 15, 700000, 0x81 },
    { 24, 10000, 0x90 }, { 26, 400000, 0x82 }, { 28, 890000, 0x81 }, { 33, 20000, 0x8A },
    { 37, 600000, 0x8B }, { 41, 80000, 0x8A },
};
enum { FRAME_MCLK = 262 * 3420, PLAY_FRAMES = 52 };

/*
 * The player reproduces md_dac's writes: the same values, each within two
 * ring samples of its master-clock time (EXP-0033). Pacing is held still:
 * the published time keeps the lead at its target.
 */
static void test_player_matches_md_dac(void)
{
    static ym_scsp_t s;
    static md_dac_t dac;
    const ym_scsp_io_t io = { rec_reg16, rec_ram_read16, rec_ram8, rec_ram16, rec_wait, NULL, g_ram };
    memset(g_ram, 0, sizeof(g_ram));
    make_zram();
    ym_scsp_init(&s, &io);
    seq_drain(0u);
    md_dac_init(&dac);
    ym(&s, 0, 0x2B, 0x80);
    g_ref_log_count = 0u;
    g_ref_plays = 0u;
    static md_dac_write_t writes[65536];
    size_t n_writes = 0u;
    unsigned next = 0u;
    uint32_t ym_end = 0u;
    uint32_t rem = 0u;
    for (unsigned f = 0; f < PLAY_FRAMES; f++) {
        while (next < sizeof(k_plays) / sizeof(k_plays[0]) && k_plays[next].frame == f) {
            md_dac_request(&dac, g_zram, g_rom, sizeof(g_rom), k_plays[next].request,
                (int64_t)f * FRAME_MCLK + k_plays[next].mclk);
            play(&s, k_plays[next].mclk, k_plays[next].request);
            next++;
        }
        n_writes += md_dac_run(&dac, (int64_t)(f + 1u) * FRAME_MCLK, writes + n_writes,
            sizeof(writes) / sizeof(writes[0]) - n_writes);
        rem += FRAME_MCLK;
        ym_end += rem / 1008u;
        rem %= 1008u;
        const uint32_t end_ring = (uint32_t)(((uint64_t)ym_end * 44100u) / 53267u) + 1800u;
        put_be16(SEQ_CONTROL + 4u, (uint16_t)(end_ring - 1800u));
        ym_scsp_flush(&s, ym_end);
        seq_drain(end_ring - 1800u);
        assert(s.dac_shift == 1800);
    }
    assert(n_writes > 5000u);
    /*
     * Play by play: the same values, each within two ring samples of its
     * master-clock time. A request cuts the play in progress at its time
     * (EXP-0061), which md_dac takes in master clocks and the player on the
     * ring, up to two samples apart: a write next to the request may be in
     * one and not the other. The next play then starts after that write in
     * the one that has it, at most a write period (under 8 samples) later,
     * and so may hold one write more or less again when it is cut.
     */
    size_t n = 0u;
    unsigned off_by_two = 0u;
    size_t k = 0u;
    size_t r = 0u;
    unsigned plays = 0u;
    int16_t slack = 2;
    while (k < n_writes && r < g_ref_log_count) {
        assert(writes[k].request != 0u);
        const uint16_t play = g_ref_log_play[r];
        size_t md_len = 1u;
        while (k + md_len < n_writes && writes[k + md_len].request == 0u) {
            md_len++;
        }
        size_t ref_len = 0u;
        while (r + ref_len < g_ref_log_count && g_ref_log_play[r + ref_len] == play) {
            ref_len++;
        }
        const size_t common = md_len < ref_len ? md_len : ref_len;
        for (size_t i = 0; i < common; i++) {
            assert(g_ref_log_value[r + i] == writes[k + i].value);
            const uint32_t expect =
                1800u + (uint32_t)((writes[k + i].mclk * 44100) / 53693136);
            const int16_t d = (int16_t)(uint16_t)(g_ref_log_at[r + i] - (uint16_t)expect);
            assert(d >= -slack && d <= slack);
            off_by_two += d == -2 || d == 2;
        }
        const size_t len_slack = slack == 2 ? 1u : 2u;
        assert(md_len <= ref_len + len_slack && ref_len <= md_len + len_slack);
        slack = md_len == ref_len ? 2 : 2 + 8;
        n += common;
        k += md_len;
        r += ref_len;
        plays++;
    }
    assert(plays >= 5u && k == n_writes && r == g_ref_log_count);
    /* The cache holds the ROM's bytes; a changed byte is found. */
    uint32_t first;
    assert(ym_scsp_dac_cache_check(&s, g_rom, sizeof(g_rom), &first) == 0u);
    g_ram[0x20000u + 0x400u] ^= 0xFFu;
    assert(ym_scsp_dac_cache_check(&s, g_rom, sizeof(g_rom), &first) == 1u && first == 0x20400u);
    g_ram[0x20000u + 0x400u] ^= 0xFFu;
    printf("DAC player: %u plays, %zu writes match md_dac (%u off by 2 samples)\n", plays, n,
        off_by_two);
}

/*
 * The 68000 sequencer itself, run on the mdrt 68000 core against sound RAM
 * and a register file whose slot monitor follows a clock slot at OCT 7: one
 * SCSP sample per 256 cycles, the monitored step every 32 samples.
 */
static m68k_t g_cpu;
static uint32_t g_cpu_start; /* cycles at which the sound CPU was released */
static uint32_t g_key_on_sample;
static uint32_t g_key_exec_samples[8];
static unsigned g_key_exec_count;

static uint32_t cpu_sample(void)
{
    return (uint32_t)((g_cpu.cycles - g_cpu_start) / 256u);
}

static uint16_t snd_read16(void *ctx, uint32_t addr)
{
    (void)ctx;
    if (addr >= 0x100000u && addr < 0x100F00u) {
        if (addr == 0x100408u) {
            /* Clock address = 128 x samples (16 bits), plus a start phase. */
            const uint32_t address = (cpu_sample() + 7u) * 128u;
            return (uint16_t)(((address >> 12) & 0xFu) << 7);
        }
        return g_regs[(addr - 0x100000u) >> 1];
    }
    assert(addr + 1u < sizeof(g_ram));
    return be16(addr);
}

static uint8_t snd_read8(void *ctx, uint32_t addr)
{
    const uint16_t w = snd_read16(ctx, addr & ~1u);
    return (addr & 1u) ? (uint8_t)w : (uint8_t)(w >> 8);
}

static uint32_t snd_read32(void *ctx, uint32_t addr)
{
    return ((uint32_t)snd_read16(ctx, addr) << 16) | snd_read16(ctx, addr + 2u);
}

/* 68000 writes above the DAC ring's spill area (0x18000) in sound RAM:
 * none belong there (the banked sample cache starts at 0x20000). */
static uint32_t g_stray_writes;

static void snd_write16(void *ctx, uint32_t addr, uint16_t value)
{
    (void)ctx;
    if (addr >= 0x100000u && addr < 0x100F00u) {
        const uint32_t offset = addr - 0x100000u;
        if (offset < 0x400u && (offset & 0x1Fu) == 0u && (value & 0x1000u) != 0u &&
            g_key_exec_count < 8u) {
            g_key_exec_samples[g_key_exec_count++] = cpu_sample();
        }
        if (offset == 0u && (value & 0x0800u) != 0u && g_key_on_sample == 0u) {
            g_key_on_sample = cpu_sample();
        }
        rec_reg16(NULL, offset, value);
        return;
    }
    assert(addr + 1u < sizeof(g_ram));
    g_stray_writes += addr >= 0x18000u && addr < 0x80000u;
    put_be16(addr, value);
}

static void snd_write8(void *ctx, uint32_t addr, uint8_t value)
{
    (void)ctx;
    g_stray_writes += addr >= 0x18000u && addr < 0x80000u;
    assert(addr < sizeof(g_ram));
    g_ram[addr] = value;
}

static void snd_write32(void *ctx, uint32_t addr, uint32_t value)
{
    snd_write16(ctx, addr, (uint16_t)(value >> 16));
    snd_write16(ctx, addr + 2u, (uint16_t)value);
}

static void cpu_run_samples(uint32_t samples)
{
    const uint64_t until = g_cpu.cycles + (uint64_t)samples * 256u;
    while (g_cpu.cycles < until) {
        m68k_step(&g_cpu);
        assert(!g_cpu.faulted);
    }
}

static void test_sequencer_on_68000(void)
{
    static ym_scsp_t s;
    const ym_scsp_io_t io = { rec_reg16, rec_ram_read16, rec_ram8, rec_ram16, rec_wait, NULL, g_ram };
    memset(g_regs, 0, sizeof(g_regs));
    memset(g_ram, 0, sizeof(g_ram));
    make_zram();
    ym_scsp_init(&s, &io);

    const m68k_bus_t bus = { snd_read8, snd_read16, snd_read32, snd_write8, snd_write16,
        snd_write32, NULL, NULL, NULL, NULL, NULL, 0u, NULL, NULL };
    m68k_init(&g_cpu, &bus);
    m68k_reset(&g_cpu);
    g_cpu_start = (uint32_t)g_cpu.cycles;
    assert(g_cpu.pc == 0x0400u && g_cpu.a[7] == 0x0E00u);
    /* The reference below has no underrun guard (EXP-0090), and this test
     * runs past the ring's lead to reach its FM entries' times: off. */
    assert(be16(SEQ_CONTROL + 16u) == 64u);
    put_be16(SEQ_CONTROL + 16u, 0x8000u);
    cpu_run_samples(16u);
    assert(be16(SEQ_CONTROL + 6u) == 0x5351u);  /* running */
    assert((slot_reg(24, 0) & 0x0800u) != 0u);  /* DAC keyed on at once */

    /* Frame 1: a note on channel 1 written 300 YM samples in, and a DAC
     * sample played. */
    ym(&s, 0, 0x2B, 0x80);
    play(&s, 50000u, 0x81);
    ym(&s, 0, 0xB0, 7u);
    ym(&s, 0, 0xB4, 0xC0);
    ym(&s, 0, 0xA4, (4u << 3) | 4u);
    ym(&s, 0, 0xA0, 0x0E);
    ym(&s, 0, 0x28, 0xF0);
    ym_scsp_at(&s, 300u);
    cpu_run_samples(735u);
    ym_scsp_flush(&s, 889u);
    const uint32_t due = 1800u + (300u * 44100u) / 53267u;
    g_key_on_sample = 0u;
    g_key_exec_count = 0u;
    cpu_run_samples(due + 100u - cpu_sample());
    /* Applied from its time: within one 32-sample clock step, plus about
     * a sample for each of the frame's entries queued before the key-on. */
    assert(s.seq_write < 64u);
    assert(g_key_on_sample >= due && g_key_on_sample <= due + 32u + s.seq_write);
    assert((slot_reg(0, 0) & 0x0800u) != 0u && (slot_reg(18, 0) & 0x0800u) != 0u);

    /* Frame 2: a re-trigger: the key-on executes at least a sample after
     * the key-off. */
    ym(&s, 0, 0x28, 0x00);
    ym(&s, 0, 0x28, 0xF0);
    ym_scsp_at(&s, 889u + 10u);
    play(&s, 400000u, 0x82); /* cuts 0x81 short */
    ym_scsp_flush(&s, 2u * 889u);
    g_key_exec_count = 0u;
    cpu_run_samples(2000u);
    assert(g_key_exec_count == 2u);
    assert(g_key_exec_samples[1] > g_key_exec_samples[0]);

    /* Frames 3-6: the sample plays on; DAC output off and on again; then
     * banked samples from the cached ROM bank (EXP-0054). */
    for (unsigned f = 3; f <= 6u; f++) {
        if (f == 4u || f == 5u) {
            ym(&s, 0, 0x2B, f == 4u ? 0x00 : 0x80);
        }
        if (f == 5u) {
            play(&s, 100000u, 0x8Bu);
        } else if (f == 6u) {
            play(&s, 700000u, 0x8Au);
        }
        cpu_run_samples(735u);
        ym_scsp_flush(&s, f * 889u);
    }
    cpu_run_samples(3000u);

    /* The 68000 played exactly what the C reference plays from the same
     * queue entries. */
    assert(be16(DAC_READ) == be16(DAC_WRITE) && s.dac_write < DAC_ENTRIES);
    static uint8_t ring[4096];
    static uint8_t state[S_LUT];
    memcpy(ring, g_ram + DAC_RING, sizeof(ring));
    memcpy(state, g_ram + STATE, sizeof(state));
    assert(stw(S_FILLED) == (uint16_t)s.dac_filled);
    memset(g_ram + DAC_RING, 0, sizeof(ring));
    memset(g_ram + STATE, 0, S_LUT);
    stw_set(S_FILLED, 1800u);
    put_be16(DAC_READ, 0u);
    while (ref_dac_pass()) {
    }
    assert(memcmp(ring, g_ram + DAC_RING, sizeof(ring)) == 0);
    assert(memcmp(state, g_ram + STATE, sizeof(state)) == 0);
    unsigned distinct = 0u;
    for (unsigned i = 1; i < sizeof(ring); i++) {
        distinct += ring[i] != ring[i - 1u];
    }
    assert(distinct > 500u);

    /* Every queued write reached the registers: they match the shadow. */
    assert(be16(SEQ_CONTROL + 2u) == be16(SEQ_CONTROL));
    for (unsigned slot = 0; slot < 32u; slot++) {
        for (unsigned word = 0; word < 12u; word++) {
            assert((slot_reg(slot, word) & ~0x1000u) == (s.slot[slot][word] & ~0x1000u));
        }
    }
    /* The published time follows the clock, within the step phase at which
     * the sound CPU started. */
    const int16_t off = (int16_t)(uint16_t)(cpu_sample() - be16(SEQ_CONTROL + 4u));
    assert(off >= -32 && off <= 40);
    assert(s.seq_dropped == 0u);

}

/*
 * A busy frame: sample 0x82 at delay 1 writes about every 2.6 ring samples,
 * about 285 writes a frame. With frames at the SCSP's rate, the sound CPU
 * (256 cycles per sample, 188,160 per frame) must decode and fill a frame
 * well within that; Mednafen adds wait states this core does not.
 */
static void test_player_keeps_up_on_68000(void)
{
    static ym_scsp_t s;
    const ym_scsp_io_t io = { rec_reg16, rec_ram_read16, rec_ram8, rec_ram16, rec_wait, NULL, g_ram };
    memset(g_regs, 0, sizeof(g_regs));
    memset(g_ram, 0, sizeof(g_ram));
    make_zram();
    ym_scsp_init(&s, &io);
    const m68k_bus_t bus = { snd_read8, snd_read16, snd_read32, snd_write8, snd_write16,
        snd_write32, NULL, NULL, NULL, NULL, NULL, 0u, NULL, NULL };
    m68k_init(&g_cpu, &bus);
    m68k_reset(&g_cpu);
    g_cpu_start = (uint32_t)g_cpu.cycles;
    ym(&s, 0, 0x2B, 0x80);
    play(&s, 0u, 0x82);
    uint64_t worst = 0u;
    for (unsigned f = 1; f <= 4u; f++) {
            const uint16_t pos = stw(S_POS);
        ym_scsp_flush(&s, f * 889u);
        const uint64_t start = g_cpu.cycles;
        while (be16(DAC_READ) != be16(DAC_WRITE)) {
            m68k_step(&g_cpu);
        }
        const uint64_t spent = g_cpu.cycles - start;
        printf("68000 cycles for frame %u of sample 0x82: %llu (%u sample bytes)\n", f,
            (unsigned long long)spent, (unsigned)(stw(S_POS) - pos));
        if (f >= 2u) {
            assert(stw(S_ACTIVE) != 0u && stw(S_POS) - pos > 80u);
            worst = spent > worst ? spent : worst;
        }
        assert(cpu_sample() < f * 735u);
        cpu_run_samples(f * 735u - cpu_sample());
    }
    assert(s.dac_shift >= 1800 - 4 * 32 && s.dac_shift <= 1800 + 4 * 32); /* nudges only (DAC_NUDGE 32) */
    assert(worst < 188160u / 2u);
}

/* The DSP program the BIOS leaves running writes into sound RAM over the
 * banked sample cache: init clears it (EXP-0054). */
static void test_init_clears_dsp_program(void)
{
    static ym_scsp_t s;
    const ym_scsp_io_t io = { rec_reg16, rec_ram_read16, rec_ram8, rec_ram16, rec_wait, NULL, g_ram };
    for (unsigned i = 0x800u / 2u; i < 0xC00u / 2u; i++) {
        g_regs[i] = 0xA5A5u;
    }
    ym_scsp_init(&s, &io);
    for (unsigned i = 0x800u / 2u; i < 0xC00u / 2u; i++) {
        assert(g_regs[i] == 0u);
    }
}

/* The whole state init leaves, over whatever another program left (0xA5): each slot's control, SA,
 * LSA, LEA, EG1, EG2, TL, pitch, LFO, ISEL and send; 0xA5A5 where the driver's writes set it first. */
static void test_init_sets_every_slot_and_table(void)
{
    static ym_scsp_t s;
    const ym_scsp_io_t io = { rec_reg16, rec_ram_read16, rec_ram8, rec_ram16, rec_wait, NULL, g_ram };
    enum { NOT = 0xA5A5 };
    static const struct { unsigned first, last; uint16_t want[11]; } k_slots[] = {
        { 0u, 23u, { 0x0020u, 0x1000u, 0u, 1024u, NOT, NOT, 0xFFu, NOT, 0u, 0u, 0u } },            /* operators: the sine */
        { 24u, 24u, { 0u, 0x6000u, 0u, 4096u, 0x1Fu, 0x1Fu, 0x100u, 0u, 0u, 0u, 0u } },            /* the DAC's ring */
        { 25u, 27u, { 0u, 0x1800u, 0u, 32u, 0x1Fu, 0x1Fu, 0xFFu, NOT, 0u, 0u, 0xA000u } },         /* PSG tones: the square */
        { 28u, 28u, { 0u, 0x3000u, 0u, 57337u, 0x1Fu, 0x1Fu, 0xFFu, NOT, 0u, 0u, 0xA000u } },      /* noise */
        { 29u, 29u, { 0x1820u, 0x1000u, 0u, 0xFFFFu, NOT, 0x8000u, 0x1FFu, 0x3800u, 0u, 0u, 0u } }, /* the clock */
        { 30u, 30u, { 0u, NOT, NOT, NOT, NOT, NOT, 0x2FFu, NOT, 0u, 0u, 0u } },                     /* a zero input: no write to the stack */
        { 31u, 31u, { 0u, NOT, NOT, NOT, NOT, NOT, 0xFFu, NOT, 0u, 0u, 0u } },
    };
    static const uint8_t k_word[11] = { 0u, 1u, 2u, 3u, 4u, 5u, 6u, 8u, 9u, 10u, 11u };
    static ym_scsp_t fresh;
    ym_scsp_init(&fresh, &io);
    memset(&s, 0xA5, sizeof(s)); /* what the other mode left */
    memset(g_regs, 0xA5, sizeof(g_regs));
    memset(g_ram, 0xA5, sizeof(g_ram));
    const unsigned waits = g_waits;
    ym_scsp_init(&s, &io);
    assert(memcmp(&s, &fresh, sizeof(s)) == 0);
    assert(s.psg_dirty && s.dac_value == 0x80u && s.dac_filled == 1800u && s.seq_wait_left == 64u);
    assert(s.slot[29][0] == 0x0820u); /* the clock's key bit, for the next execute */
    for (unsigned i = 0; i < 24u; i++) {
        assert(s.step[i] == 0xFFFFFFFFu && s.psg_pitch[i % 4u] == 0x4000u && s.psg_atten[i % 4u] == 15u);
    }
    assert(g_waits == waits + 1u);
    for (unsigned k = 0; k < sizeof(k_slots) / sizeof(k_slots[0]); k++) {
        for (unsigned slot = k_slots[k].first; slot <= k_slots[k].last; slot++) {
            for (unsigned i = 0; i < 11u; i++) {
                assert(g_regs[slot * 16u + k_word[i]] == k_slots[k].want[i]);
            }
        }
    }
    assert(g_regs[0x400u / 2u] == 0x020Fu && g_regs[0x408u / 2u] == 29u << 11); /* 4 Mbit, volume 15; the clock's slot */

    for (unsigned v = 0; v < 256u; v++) { /* the sound CPU's vectors: stack, entry, the program's last word */
        assert(be16(4u * v) == 0u && be16(4u * v + 2u) == (v == 0u ? 0x0E00u : v == 1u ? 0x0400u : be16(8u + 2u)));
    }
    assert(be16(be16(8u + 2u)) == 0x60FEu); /* bra to itself */
    for (unsigned i = 0; i < 0x2000u; i++) {
        assert(g_ram[MIRROR + i] == 0u && (i >= 4096u || g_ram[DAC_RING + i] == 0u));
    }
    for (unsigned i = 0; i < 32u; i++) {
        assert(be16(0x1800u + 2u * i) == (i < 16u ? 0x6000u : 0xA000u) && (i >= 16u || g_ram[0x1900u + i] == (i == 0u ? 0x60u : 0xA0u)));
    }
    /* White noise: the SN76489's 16-bit register from $8000, taps 0 and 3, a period of 57,337. */
    for (uint32_t i = 0, r = 0x8000u; i < 57337u; i++) {
        r = r >> 1 | ((r ^ r >> 3) & 1u) << 15;
        assert(g_ram[0x3000u + i] == ((r & 1u) != 0u ? 0x60u : 0xA0u));
    }
    assert(be16(0x1000u) == 0u && be16(0x1000u + 512u) == 32767u && (int16_t)be16(0x1000u + 1536u) == -32767);
    /* The control words and the player's state are zero but the ring's lead, the guard and what waits in the queue. */
    for (unsigned i = 0; i < 0xC0u; i += 2u) {
        assert(i == 0u || be16(SEQ_CONTROL + i) == (i == 16u ? 64u : i == 0x50u ? 1800u : 0u));
    }
    assert(be16(SEQ_CONTROL) != 0u);
    seq_drain(0u); /* the keys, at the sequencer's time 0: loops, 8 bits for the noise and the DAC */
    assert(g_regs[24u * 16u] == 0x1831u && g_regs[28u * 16u] == 0x0830u);
    for (unsigned slot = 25u; slot < 28u; slot++) {
        assert(g_regs[slot * 16u] == 0x0820u);
    }
}

/*
 * YM2612 LFO on the SCSP's per-slot LFO (EXP-0054): pitch depth (FMS) on
 * all four slots of the channel, amplitude depth (AMS) on operators with AM
 * on; rate and depths from the nearest SCSP steps (MAME's tables). Word:
 * LFOF bits 14-10, PLFOWS 9-8 (2: triangle), PLFOS 7-5, ALFOWS 4-3, ALFOS 2-0.
 */
static void test_lfo(void)
{
    static ym_scsp_t s;
    const ym_scsp_io_t io = { rec_reg16, rec_ram_read16, rec_ram8, rec_ram16, rec_wait, NULL, g_ram };
    memset(g_regs, 0, sizeof(g_regs));
    ym_scsp_init(&s, &io);
    ym(&s, 0, 0x22, 0x0C);       /* on, 6.88 Hz: LFOF 21 (7.18 Hz) */
    ym(&s, 0, 0xB4, 0xC4);       /* channel 1: FMS 4 (14 cents): PLFOS 2 (13.5) */
    ym(&s, 1, 0xB4, 0xF3);       /* channel 4: AMS 3 (11.8 dB): ALFOS 6; FMS 3: PLFOS 2 */
    ym(&s, 1, 0x60, 0x80);       /* channel 4 O1: AM on */
    ym_scsp_flush(&s, 889u);
    const uint16_t pm = (uint16_t)((21u << 10) | (2u << 8) | (2u << 5));
    for (unsigned op = 0; op < 4u; op++) {
        assert(s.slot[op * 6u + 0u][9] == pm);
        const uint16_t am = op == 0u ? (uint16_t)((2u << 3) | 6u) : 0u;
        assert(s.slot[op * 6u + 3u][9] == (uint16_t)(pm | am));
        assert(s.slot[op * 6u + 1u][9] == 0u); /* FMS 0, AMS 0 */
    }
    ym(&s, 0, 0x22, 0x00);       /* LFO off: no modulation anywhere */
    ym_scsp_flush(&s, 2u * 889u);
    for (unsigned op = 0; op < 4u; op++) {
        assert(s.slot[op * 6u + 0u][9] == 0u && s.slot[op * 6u + 3u][9] == 0u);
    }
}

/*
 * A long stall with the DAC idle (no frames while the SCSP runs on, as at
 * boot or loading) once made the sound CPU fill run on through sound RAM,
 * over the banked sample cache (EXP-0054).
 */
static void test_player_long_gap_stays_in_ring(void)
{
    static ym_scsp_t s;
    const ym_scsp_io_t io = { rec_reg16, rec_ram_read16, rec_ram8, rec_ram16, rec_wait, NULL, g_ram };
    memset(g_regs, 0, sizeof(g_regs));
    memset(g_ram, 0, sizeof(g_ram));
    ym_scsp_init(&s, &io);
    const m68k_bus_t bus = { snd_read8, snd_read16, snd_read32, snd_write8, snd_write16,
        snd_write32, NULL, NULL, NULL, NULL, NULL, 0u, NULL, NULL };
    m68k_init(&g_cpu, &bus);
    m68k_reset(&g_cpu);
    g_cpu_start = (uint32_t)g_cpu.cycles;
    cpu_run_samples(16u);
    g_stray_writes = 0u;
    uint32_t ym_end = 0u;
    for (unsigned f = 1; f <= 60u; f++) {
        cpu_run_samples(f == 20u ? 20000u : 735u);
        ym_end += 889u;
        ym_scsp_flush(&s, ym_end);
    }
    cpu_run_samples(3000u);
    assert(g_stray_writes == 0u);
    assert(be16(DAC_READ) == be16(DAC_WRITE));
}

/*
 * EXP-0090: when no frame arrives, the sound CPU fills the ring ahead of
 * playback with the held value, so the slot never plays samples a ring's
 * length old; each fill is counted at control +14. While frames keep up it
 * never fills.
 */
static void test_underrun_guard_holds_the_ring(void)
{
    static ym_scsp_t s;
    const ym_scsp_io_t io = { rec_reg16, rec_ram_read16, rec_ram8, rec_ram16, rec_wait, NULL, g_ram };
    memset(g_regs, 0, sizeof(g_regs));
    memset(g_ram, 0, sizeof(g_ram));
    make_zram();
    ym_scsp_init(&s, &io);
    const m68k_bus_t bus = { snd_read8, snd_read16, snd_read32, snd_write8, snd_write16,
        snd_write32, NULL, NULL, NULL, NULL, NULL, 0u, NULL, NULL };
    m68k_init(&g_cpu, &bus);
    m68k_reset(&g_cpu);
    g_cpu_start = (uint32_t)g_cpu.cycles;
    cpu_run_samples(16u);
    ym(&s, 0, 0x2B, 0x80);
    play(&s, 50000u, 0x81);
    uint32_t ym_end = 0u;
    for (unsigned f = 1; f <= 8u; f++) {
        cpu_run_samples(735u);
        ym_end += 889u;
        ym_scsp_flush(&s, ym_end);
    }
    cpu_run_samples(400u);
    assert(be16(DAC_READ) == be16(DAC_WRITE));
    assert(be16(SEQ_CONTROL + 14u) == 0u);

    /* Mark everything ahead of the fill point; a stall must replace the
     * marks it plays over with the held value. */
    const uint16_t filled = stw(S_FILLED);
    const uint8_t held = (uint8_t)stw(S_HELD);
    assert(held != 0x5Au);
    for (unsigned k = 0; k < 2048u; k++) {
        g_ram[DAC_RING + ((filled + k) & 0xFFFu)] = 0x5Au;
    }
    cpu_run_samples(3000u);
    const uint16_t now = be16(SEQ_CONTROL + 4u);
    assert(be16(SEQ_CONTROL + 14u) > 0u);
    assert((int16_t)(uint16_t)(stw(S_FILLED) - now) >= 32);
    for (uint16_t at = filled; (int16_t)(uint16_t)(now + 32u - at) > 0; at++) {
        assert(g_ram[DAC_RING + (at & 0xFFFu)] == held);
    }

    /* The next frame finds the lead gone and jumps forward, as before. */
    const uint32_t jumps = s.dac_jumps_fwd;
    ym_end += 889u;
    ym_scsp_flush(&s, ym_end);
    assert(s.dac_jumps_fwd == jumps + 1u);
    cpu_run_samples(735u);
    assert(be16(DAC_READ) == be16(DAC_WRITE));
}

/*
 * The sound CPU's wrap routine with the ring pointer exactly at the ring's
 * end: nothing to copy (EXP-0054: a zero count made dbra copy 65,536 bytes,
 * over the banked sample cache). Called directly on the 68000 core.
 */
static void test_wrap_at_ring_end(void)
{
    static ym_scsp_t s;
    const ym_scsp_io_t io = { rec_reg16, rec_ram_read16, rec_ram8, rec_ram16, rec_wait, NULL, g_ram };
    memset(g_regs, 0, sizeof(g_regs));
    memset(g_ram, 0, sizeof(g_ram));
    ym_scsp_init(&s, &io);
    /* cmpa.l #$17000,a6: the routine's first instruction, once in the program. */
    static const uint8_t k_wrap[6] = { 0xBD, 0xFC, 0x00, 0x01, 0x70, 0x00 };
    uint32_t wrap = 0u;
    unsigned found = 0u;
    for (uint32_t at = 0x400u; at + 6u < 0x1000u; at += 2u) {
        if (memcmp(g_ram + at, k_wrap, sizeof(k_wrap)) == 0) {
            wrap = at;
            found++;
        }
    }
    assert(found == 1u);
    const uint32_t halt = ((uint32_t)be16(8u) << 16) | be16(10u); /* every other vector */
    const m68k_bus_t bus = { snd_read8, snd_read16, snd_read32, snd_write8, snd_write16,
        snd_write32, NULL, NULL, NULL, NULL, NULL, 0u, NULL, NULL };
    m68k_init(&g_cpu, &bus);
    m68k_reset(&g_cpu);
    g_cpu_start = (uint32_t)g_cpu.cycles;
    g_cpu.a[6] = 0x17000u;
    g_cpu.a[7] -= 4u;
    put_be16(g_cpu.a[7], (uint16_t)(halt >> 16));
    put_be16(g_cpu.a[7] + 2u, (uint16_t)halt);
    g_cpu.pc = wrap;
    g_stray_writes = 0u;
    for (unsigned i = 0; i < 1000u && g_cpu.pc != halt; i++) {
        m68k_step(&g_cpu);
        assert(!g_cpu.faulted);
    }
    assert(g_cpu.pc == halt);
    assert(g_stray_writes == 0u && g_cpu.a[6] == 0x16000u);
}

/*
 * EXP-0065: the sequencer keeps time in wave samples (128 per SCSP sample)
 * in 32 bits, so its clock passes 2^31 after 16,777,216 SCSP samples (380 s
 * after the sound CPU starts). An entry due in the clock step that crosses
 * it must still be applied and the queue keep draining. The sound CPU's
 * clock and the SH-2's timeline are moved on together by whole turns of
 * 65,536 samples, so the published time, the DAC times and the ring
 * positions are as they were; then a frame's writes are timed just before
 * the crossing.
 */
static void test_queue_drains_across_clock_sign_change(void)
{
    static ym_scsp_t s;
    const ym_scsp_io_t io = { rec_reg16, rec_ram_read16, rec_ram8, rec_ram16, rec_wait, NULL, g_ram };
    memset(g_regs, 0, sizeof(g_regs));
    memset(g_ram, 0, sizeof(g_ram));
    make_zram();
    ym_scsp_init(&s, &io);
    const m68k_bus_t bus = { snd_read8, snd_read16, snd_read32, snd_write8, snd_write16,
        snd_write32, NULL, NULL, NULL, NULL, NULL, 0u, NULL, NULL };
    m68k_init(&g_cpu, &bus);
    m68k_reset(&g_cpu);
    g_cpu_start = (uint32_t)g_cpu.cycles;
    cpu_run_samples(16u); /* running, idle: d5 is only the clock */
    const uint32_t jump = 255u * 65536u;
    const uint32_t crossing = 0x01000000u; /* SCSP samples: 2^31 wave samples */
    g_cpu.d[5] += jump << 7;
    s.scsp_now += jump;
    s.dac_filled += jump;
    s.frame_ring += jump;
    s.dac_shift += (int32_t)jump;

    ym(&s, 0, 0xB0, 7u);
    ym(&s, 0, 0xB4, 0xC0);
    ym(&s, 0, 0x28, 0xF0);
    uint32_t ym_end = 0u;
    uint32_t placed = 0u;
    for (unsigned f = 1; f <= 120u; f++) {
        cpu_run_samples(735u);
        /* A pitch change every frame: four slot writes. */
        ym(&s, 0, 0xA4, (4u << 3) | 4u);
        ym(&s, 0, 0xA0, (uint8_t)(f * 7u));
        uint32_t at = ym_end + 100u;
        if (placed == 0u) {
            for (uint32_t y = ym_end; y < ym_end + 889u; y++) {
                const uint32_t t = s.frame_ring + (((y - s.frame_ym) * 54260u) >> 16);
                if (t >= crossing - 8u && t < crossing) {
                    at = y;
                    placed = f;
                    break;
                }
            }
        }
        ym_scsp_at(&s, at);
        ym_end += 889u;
        ym_scsp_flush(&s, ym_end);
    }
    cpu_run_samples(3000u);
    printf("clock sign change: entry before it queued in frame %u; clock %08X; queue %03X/%03X\n",
        placed, g_cpu.d[5], be16(SEQ_CONTROL + 2u), be16(SEQ_CONTROL));
    assert(placed != 0u);
    assert((g_cpu.d[5] >> 7) - crossing > 20000u && (g_cpu.d[5] >> 7) - crossing < 0x100000u);
    assert(be16(SEQ_CONTROL + 2u) == be16(SEQ_CONTROL));
    assert(s.seq_dropped == 0u);
    for (unsigned slot = 0; slot < 32u; slot++) {
        for (unsigned word = 0; word < 12u; word++) {
            assert((slot_reg(slot, word) & ~0x1000u) == (s.slot[slot][word] & ~0x1000u));
        }
    }
}

/*
 * EXP-0065: with a sound CPU that does not drain, a frame waits at most a
 * small, fixed number of samples for queue space (it was 4,096 a frame),
 * drops what does not fit and counts it; once the queue drains again, the
 * next frame sends the settings that were dropped.
 */
static void burst_frames(ym_scsp_t *s, bool drain, unsigned *worst_waits)
{
    ym(s, 0, 0x28, 0xF0);
    ym(s, 0, 0x28, 0xF1);
    ym(s, 0, 0x28, 0xF2);
    for (unsigned f = 1; f <= 80u; f++) {
        for (unsigned part = 0; part < 2u; part++) {
            for (unsigned c = 0; c < 3u; c++) {
                ym(s, part, (uint8_t)(0xA4u + c), (uint8_t)((3u << 3) | (f & 3u)));
                ym(s, part, (uint8_t)(0xA0u + c), (uint8_t)(f * 11u + c));
                ym(s, part, (uint8_t)(0x40u + c), (uint8_t)(f & 0x3Fu));
            }
        }
        const unsigned before = g_waits;
        ym_scsp_flush(s, f * 889u);
        const unsigned waits = g_waits - before;
        *worst_waits = waits > *worst_waits ? waits : *worst_waits;
        if (drain) {
            seq_drain(s->seq_time + 100000u);
        }
    }
}

static void test_full_queue_wait_is_bounded(void)
{
    static ym_scsp_t ok;
    static ym_scsp_t s;
    const ym_scsp_io_t io = { rec_reg16, rec_ram_read16, rec_ram8, rec_ram16, rec_wait, NULL, NULL };
    unsigned worst = 0u;
    memset(g_regs, 0, sizeof(g_regs));
    memset(g_ram, 0, sizeof(g_ram));
    ym_scsp_init(&ok, &io);
    g_waits = 0u;
    burst_frames(&ok, true, &worst);
    assert(ok.seq_waits == 0u && ok.seq_dropped == 0u && worst == 0u);

    memset(g_regs, 0, sizeof(g_regs));
    memset(g_ram, 0, sizeof(g_ram));
    ym_scsp_init(&s, &io);
    g_waits = 0u;
    worst = 0u;
    burst_frames(&s, false, &worst);
    printf("full queue: %u waits, %u dropped, at most %u samples waited a frame; "
           "DAC jumps %u forward, %u back\n", (unsigned)s.seq_waits, (unsigned)s.seq_dropped,
        worst, (unsigned)s.dac_jumps_fwd, (unsigned)s.dac_jumps_back);
    assert(s.seq_waits > 0u && s.seq_dropped > 0u);
    assert(worst > 0u && worst <= 64u);
    assert(s.dac_jumps_back > 0u); /* its clock stood still while the ring filled */
    /* The sound CPU catches up; the next frame sends what was dropped. */
    seq_drain(s.seq_time + 100000u);
    ym_scsp_flush(&s, 81u * 889u);
    seq_drain(s.seq_time + 100000u);
    assert(be16(SEQ_CONTROL + 2u) == be16(SEQ_CONTROL));
    for (unsigned slot = 0; slot < 24u; slot++) {
        for (unsigned word = 0; word < 12u; word++) {
            assert(s.slot[slot][word] == ok.slot[slot][word]);
            assert((slot_reg(slot, word) & ~0x1000u) == (s.slot[slot][word] & ~0x1000u));
        }
    }
}

/* A PCM key after a flush: key off, the words, a delay, key on, all queued
 * at the flushed frame's time and committed. */
static void test_slot_key_is_queued_at_the_frame_time(void)
{
    static ym_scsp_t s;
    const ym_scsp_io_t io = { rec_reg16, rec_ram_read16, rec_ram8, rec_ram16, rec_wait, NULL, NULL };
    memset(g_regs, 0, sizeof(g_regs));
    memset(g_ram, 0, sizeof(g_ram));
    ym_scsp_init(&s, &io);
    seq_drain(0u);
    ym_scsp_flush(&s, 889u);
    const uint16_t first = s.seq_write;
    const uint32_t t = s.seq_time;
    uint16_t w[12] = { 0u };
    w[1] = 0x1234u; /* SA */
    w[8] = 0x0400u; /* pitch */
    ym_scsp_slot_key(&s, 31u, 0x0012u, w);
    assert(be16(SEQ_CONTROL) == s.seq_write); /* committed */
    assert(((s.seq_write - first) & (SEQ_ENTRIES - 1u)) == 1u + 11u + 1u + 1u);
    for (unsigned k = 0; k < 14u; k++) {
        const uint32_t at = SEQ_QUEUE + 8u * ((first + k) & (SEQ_ENTRIES - 1u));
        assert((((uint32_t)be16(at) << 16) | be16(at + 2u)) == t);
        const uint16_t off = be16(at + 4u), v = be16(at + 6u);
        if (k == 0u) assert(off == 31u * 0x20u && v == (0x0012u | 0x1000u));
        if (k == 1u) assert(off == 31u * 0x20u + 2u && v == 0x1234u);
        if (k == 12u) assert(off == 0xFFFFu);
        if (k == 13u) assert(off == 31u * 0x20u && v == (0x0012u | 0x0800u | 0x1000u));
    }
}

int main(void)
{
    test_slot_key_is_queued_at_the_frame_time();
    test_full_queue_wait_is_bounded();
    test_queue_drains_across_clock_sign_change();
    test_init_clears_dsp_program();
    test_init_sets_every_slot_and_table();
    test_wrap_at_ring_end();
    test_player_long_gap_stays_in_ring();
    test_underrun_guard_holds_the_ring();
    test_lfo();
    test_dac_lead_is_paced_by_the_sequencer_clock();
    test_dac_drift_is_steered_gradually();
    test_player_matches_md_dac();
    test_sequencer_on_68000();
    test_player_keeps_up_on_68000();
    test_pitch_matches_ym_frequency();
    test_rate_conversion();
    test_algorithm_feedback_keys_and_dac();
    printf("ALL test_ym_scsp CHECKS PASSED\n");
    return 0;
}
