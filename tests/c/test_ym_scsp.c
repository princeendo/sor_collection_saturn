#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "m68k.h"
#include "ym_scsp.h"

/* Recording backend: the SCSP register file and sound RAM as plain arrays. */
static uint16_t g_regs[0x800];
static uint8_t g_ram[0x20000] __attribute__((aligned(4)));
static unsigned g_waits;
/* SCSP samples since the DAC started. */
static uint32_t g_scsp_samples;
static unsigned g_key_executes;

/* The sequencer's layout in sound RAM (tools/audio/scsp_seq68k.py). */
enum {
    SEQ_CONTROL = 0x0F00, SEQ_QUEUE = 0x11000, SEQ_ENTRIES = 1024,
    DAC_RING = 0x2000, DAC_QUEUE = 0x0800, DAC_ENTRIES = 512,
    DAC_WRITE = SEQ_CONTROL + 8, DAC_READ = SEQ_CONTROL + 10,
    DAC_FILLED = SEQ_CONTROL + 12, DAC_HELD = SEQ_CONTROL + 16,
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

/* One DAC run as the 68000 program applies it, on `ring`; `filled` is a
 * ring offset. */
static void dac_apply(uint8_t *ring, uint16_t *filled, uint8_t *held, uint16_t word)
{
    const unsigned count = word >> 8;
    if (count == 0xFFu) {
        *filled = (uint16_t)((*filled - (word & 0xFFu)) & 0xFFFu);
        return;
    }
    for (unsigned i = 0; i < count; i++) {
        ring[*filled] = *held;
        *filled = (uint16_t)((*filled + 1u) & 0xFFFu);
    }
    *held = (uint8_t)word;
}

/*
 * A reference sequencer in C: publish the time, apply every queued DAC
 * event, then the register entries due by `now`, as the 68000 program does
 * (busy-waits count as g_waits).
 */
static void seq_drain(uint32_t now)
{
    uint16_t dac_read = be16(DAC_READ);
    uint16_t filled = (uint16_t)(be16(DAC_FILLED) - DAC_RING);
    uint8_t held = g_ram[DAC_HELD + 1u];
    while (dac_read != be16(DAC_WRITE)) {
        dac_apply(g_ram + DAC_RING, &filled, &held, be16(dac_read));
        dac_read = (uint16_t)(dac_read + 2u);
        if (dac_read == DAC_QUEUE + 2u * DAC_ENTRIES) {
            dac_read = DAC_QUEUE;
        }
    }
    put_be16(DAC_READ, dac_read);
    put_be16(DAC_FILLED, (uint16_t)(DAC_RING + filled));
    g_ram[DAC_HELD + 1u] = held;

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
        c0 += g_ram[0x2000 + i] == 0x00u;
        cc0 += g_ram[0x2000 + i] == 0x40u;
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
                assert(g_ram[0x2000 + last] == (uint8_t)f);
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

/* One run of DAC traffic: per-sample calls, or batches of up to 32. The
 * ring the reference sequencer fills is returned in `ring`. */
static void dac_traffic(bool batched, uint8_t *ring, uint32_t *filled, uint16_t *write)
{
    static ym_scsp_t s;
    const ym_scsp_io_t io = { rec_reg16, rec_ram_read16, rec_ram8, rec_ram16, rec_wait, NULL, g_ram };
    memset(g_ram, 0, sizeof(g_ram));
    ym_scsp_init(&s, &io);
    seq_drain(0u);
    uint32_t seed = 12345u;
    uint32_t now = 0u;
    for (unsigned f = 0; f < 120u; f++) {
        if (f == 3u) {
            ym(&s, 0, 0x2B, 0x80);
        } else if (f == 50u || f == 52u) {
            ym(&s, 0, 0x2B, f == 50u ? 0x00 : 0x80);
        }
        /* Busy frames, sparse frames (long runs) and repeated values. */
        const unsigned n = (f % 10u == 7u) ? 2u : 150u + (f % 90u);
        ym_scsp_dac_t batch[32];
        unsigned k = 0;
        for (unsigned i = 0; i < n; i++) {
            seed = seed * 1103515245u + 12345u;
            const uint32_t ym = f * 889u + (889u * i) / n;
            const uint8_t value = (seed >> 24) < 40u ? 0x80u : (uint8_t)(seed >> 16);
            if (!batched) {
                ym_scsp_dac(&s, ym, value);
                continue;
            }
            batch[k].ym_sample = ym;
            batch[k].value = value;
            if (++k == 32u) {
                ym_scsp_dacs(&s, batch, k);
                k = 0;
            }
        }
        if (batched && k != 0u) {
            ym_scsp_dacs(&s, batch, k);
        }
        now += 735u;
        seq_drain(now);
        ym_scsp_flush(&s, (f + 1u) * 889u);
        seq_drain(now);
    }
    memcpy(ring, g_ram + DAC_RING, 4096u);
    *filled = s.dac_filled;
    *write = s.dac_write;
}

/* The batch call queues exactly what per-sample calls do. */
static void test_dac_batches_match_single_samples(void)
{
    static uint8_t single[4096];
    static uint8_t batched[4096];
    uint32_t filled_a;
    uint32_t filled_b;
    uint16_t write_a;
    uint16_t write_b;
    dac_traffic(false, single, &filled_a, &write_a);
    dac_traffic(true, batched, &filled_b, &write_b);
    assert(filled_a == filled_b && write_a == write_b);
    assert(memcmp(single, batched, sizeof(single)) == 0);
    unsigned distinct = 0u;
    for (unsigned i = 1; i < sizeof(single); i++) {
        distinct += single[i] != single[i - 1u];
    }
    assert(distinct > 500u);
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
    put_be16(addr, value);
}

static void snd_write8(void *ctx, uint32_t addr, uint8_t value)
{
    (void)ctx;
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
    ym_scsp_init(&s, &io);

    const m68k_bus_t bus = { snd_read8, snd_read16, snd_read32, snd_write8, snd_write16,
        snd_write32, NULL, NULL, NULL, NULL, NULL, 0u, NULL, NULL };
    m68k_init(&g_cpu, &bus);
    m68k_reset(&g_cpu);
    g_cpu_start = (uint32_t)g_cpu.cycles;
    assert(g_cpu.pc == 0x0400u && g_cpu.a[7] == 0x0E00u);
    cpu_run_samples(16u);
    assert(be16(SEQ_CONTROL + 6u) == 0x5351u);  /* running */
    assert((slot_reg(24, 0) & 0x0800u) != 0u);  /* DAC keyed on at once */

    /* Frame 1: a note on channel 1 written 300 YM samples in, and DAC
     * samples. */
    ym(&s, 0, 0x2B, 0x80);
    for (unsigned i = 0; i < 40u; i++) {
        ym_scsp_dac(&s, 20u * i, (uint8_t)(0x90u + (i % 7u) * 9u));
    }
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
    for (unsigned i = 0; i < 30u; i++) {
        ym_scsp_dac(&s, 889u + 25u * i, (uint8_t)(0x70u + (i % 5u) * 11u));
    }
    ym_scsp_flush(&s, 2u * 889u);
    g_key_exec_count = 0u;
    cpu_run_samples(2000u);
    assert(g_key_exec_count == 2u);
    assert(g_key_exec_samples[1] > g_key_exec_samples[0]);

    /* The 68000 filled the DAC ring exactly as the C model of its events
     * does. */
    assert(be16(DAC_READ) == be16(DAC_WRITE));
    assert(s.dac_write > 60u && s.dac_write < DAC_ENTRIES);
    static uint8_t ring[4096];
    memset(ring, 0, sizeof(ring));
    uint16_t filled = 1800u;
    uint8_t held = 0u;
    for (unsigned i = 0; i < s.dac_write; i++) {
        dac_apply(ring, &filled, &held, be16(DAC_QUEUE + 2u * i));
    }
    assert(filled == be16(DAC_FILLED) - DAC_RING && filled == (s.dac_filled & 0xFFFu));
    assert(memcmp(ring, g_ram + DAC_RING, sizeof(ring)) == 0);
    unsigned distinct = 0u;
    for (unsigned i = 1; i < sizeof(ring); i++) {
        distinct += ring[i] != ring[i - 1u];
    }
    assert(distinct > 40u);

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

    /*
     * A combat-like frame: 220 DAC value changes, 735 ring samples. The
     * sound CPU (256 cycles per sample, 188,160 per frame) must drain it in
     * well under a frame; Mednafen adds wait states this core does not.
     */
    const uint32_t frame_ym = 3u * 889u;
    for (unsigned i = 0; i < 220u; i++) {
        ym_scsp_dac(&s, frame_ym + (889u * i) / 220u, (uint8_t)(0x40u + (i * 37u) % 128u));
    }
    ym_scsp_flush(&s, frame_ym + 889u);
    const uint64_t start = g_cpu.cycles;
    while (be16(DAC_READ) != be16(DAC_WRITE)) {
        m68k_step(&g_cpu);
    }
    const uint64_t spent = g_cpu.cycles - start;
    printf("68000 cycles for a 220-event DAC frame: %llu\n", (unsigned long long)spent);
    assert(spent < 188160u / 3u);
}

int main(void)
{
    test_dac_lead_is_paced_by_the_sequencer_clock();
    test_dac_drift_is_steered_gradually();
    test_dac_batches_match_single_samples();
    test_sequencer_on_68000();
    test_pitch_matches_ym_frequency();
    test_rate_conversion();
    test_algorithm_feedback_keys_and_dac();
    printf("ALL test_ym_scsp CHECKS PASSED\n");
    return 0;
}
