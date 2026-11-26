#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "ym_scsp.h"

/* Recording backend: the SCSP register file and sound RAM as plain arrays. */
static uint16_t g_regs[0x800];
static uint8_t g_ram[0x20000] __attribute__((aligned(4)));
static unsigned g_waits;
/* SCSP samples since the DAC started; the clock slot's monitored address
 * advances one step (4,096 samples at 32x) per 128 of them. */
static uint32_t g_scsp_samples;
static unsigned g_key_executes;

static void rec_reg16(void *ctx, uint32_t offset, uint16_t value)
{
    (void)ctx;
    assert(offset < sizeof(g_regs));
    g_regs[offset >> 1] = value;
    if (offset < 0x400u && (offset & 0x1Fu) == 0u && (value & 0x1000u) != 0u) {
        g_key_executes++;
    }
}

static uint16_t rec_read16(void *ctx, uint32_t offset)
{
    (void)ctx;
    if (offset == 0x408u) {
        return (uint16_t)(((g_scsp_samples / 128u) & 0xFu) << 7);
    }
    return g_regs[offset >> 1];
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
    const ym_scsp_io_t io = { rec_reg16, rec_read16, rec_ram8, rec_ram16, rec_wait, NULL, NULL };
    g_scsp_samples = 0u;
    memset(g_regs, 0, sizeof(g_regs));
    ym_scsp_init(&s, &io);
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
    ym_scsp_flush(&s, 889u);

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
    assert(g_waits == 1u && g_key_executes == 2u);
    assert((slot_reg(0, 0) & 0x0800u) != 0u);

    /* Key-off only: no wait. */
    ym(&s, 0, 0x28, 0x00);
    g_waits = 0u;
    g_scsp_samples += 735u;
    ym_scsp_flush(&s, 3u * 889u);
    assert(g_waits == 0u && (slot_reg(0, 0) & 0x0800u) == 0u);

    /* DAC on: channel 6 is muted and the ring holds the samples, offset. */
    ym(&s, 0, 0x2B, 0x80);
    ym_scsp_dac(&s, 3u * 889u + 100u, 0xC0);
    g_scsp_samples += 735u;
    ym_scsp_flush(&s, 4u * 889u);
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
static void test_dac_lead_is_paced_by_the_clock_slot(void)
{
    static ym_scsp_t s;
    /* This test writes the DAC ring through the direct view. */
    const ym_scsp_io_t io = { rec_reg16, rec_read16, rec_ram8, rec_ram16, rec_wait, NULL, g_ram };
    g_scsp_samples = 0u;
    ym_scsp_init(&s, &io);
    ym(&s, 0, 0x2B, 0x80);
    const uint32_t per_frame[] = { 736u, 734u, 1500u, 100u };
    uint32_t ym_end = 0u;
    for (unsigned phase = 0; phase < 4u; phase++) {
        for (unsigned f = 0; f < 200u; f++) {
            ym_end += 889u;
            g_scsp_samples += per_frame[phase];
            ym_scsp_dac(&s, ym_end - 400u, (uint8_t)(0x80u + f));
            ym_scsp_flush(&s, ym_end);
            const int32_t lead = (int32_t)(s.dac_filled - g_scsp_samples);
            assert(lead >= 800 - 128 && lead <= 2400 + 800);
            /* Unless a burst pulled the ring back into older samples, the
             * newest sample is the held value just written. */
            if (phase < 3u) {
                const uint32_t last = (s.dac_filled - 1u) & (YM_SCSP_DAC_RING - 1u);
                assert(g_ram[0x2000 + last] == (uint8_t)f);
            }
        }
    }
}

int main(void)
{
    test_dac_lead_is_paced_by_the_clock_slot();
    test_pitch_matches_ym_frequency();
    test_rate_conversion();
    test_algorithm_feedback_keys_and_dac();
    printf("ALL test_ym_scsp CHECKS PASSED\n");
    return 0;
}
