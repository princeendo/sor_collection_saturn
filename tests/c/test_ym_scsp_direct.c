/* M2.3-audio step 3: ym_scsp_init_direct writes only its own slots, straight
 * to the SCSP, with its tables where the layout says (Streamed live effects). */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "sat_audio_layout.h"
#include "ym_scsp.h"

static uint16_t g_regs[0x200];
static uint8_t g_ram[0x80000];
static uint32_t g_touched; /* slots written */
static unsigned g_waits;

static void rec_reg16(void *ctx, uint32_t offset, uint16_t value)
{
    (void)ctx;
    assert(offset < 0x400u); /* slot registers only: no master or DSP writes */
    g_regs[offset >> 1] = value;
    g_touched |= 1u << (offset >> 5);
}
static uint16_t rec_ram_read16(void *ctx, uint32_t offset)
{
    (void)ctx;
    return (uint16_t)((g_ram[offset] << 8) | g_ram[offset + 1u]);
}
static void rec_ram8(void *ctx, uint32_t offset, uint8_t value)
{
    (void)ctx;
    assert(offset < sizeof(g_ram));
    g_ram[offset] = value;
}
static void rec_ram16(void *ctx, uint32_t offset, uint16_t value)
{
    rec_ram8(ctx, offset, (uint8_t)(value >> 8));
    rec_ram8(ctx, offset + 1u, (uint8_t)value);
}
static void rec_wait(void *ctx)
{
    (void)ctx;
    g_waits++;
}
static uint16_t slot_reg(unsigned slot, unsigned reg) { return g_regs[(slot * 0x20u + reg) >> 1]; }
static void ym(ym_scsp_t *s, uint8_t reg, uint8_t v)
{
    ym_scsp_write(s, 0u, reg);
    ym_scsp_write(s, 1u, v);
}

int main(void)
{
    static ym_scsp_t s;
    const ym_scsp_io_t io = { rec_reg16, rec_ram_read16, rec_ram8, rec_ram16, rec_wait, NULL, NULL };
    const uint32_t noise = 0x4E7D0u; /* in the SFX bank, past 64 KiB */
    const ym_scsp_direct_t d = { 1u << SAT_AUDIO_FX_FM_CH, SAT_AUDIO_PSG_SLOT0, SAT_AUDIO_FX_SINE,
        SAT_AUDIO_PSG_SQUARE, SAT_AUDIO_FX_PERIODIC, noise };
    static ym_scsp_t fresh;
    ym_scsp_init_direct(&fresh, &io, &d);
    memset(&s, 0xA5, sizeof s); /* what Synthesized left, and another program */
    memset(g_regs, 0xA5, sizeof g_regs);
    memset(g_ram, 0xA5, sizeof g_ram);
    g_touched = 0u;
    ym_scsp_init_direct(&s, &io, &d);
    assert(memcmp(&s, &fresh, sizeof s) == 0); /* nothing of the old state stays */
    for (unsigned k = 0; k < 4u; k++) {
        assert((s.slot[SAT_AUDIO_PSG_SLOT0 + k][0] & 0x1000u) == 0u); /* a later control word is no key execute */
    }
    const uint32_t mine = (1u << 2) | (1u << 8) | (1u << 14) | (1u << 20) | (0xFu << SAT_AUDIO_PSG_SLOT0);
    assert(g_touched == mine);
    assert(rec_ram_read16(NULL, SAT_AUDIO_FX_SINE + 2u * 256u) > 0x7000u); /* the sine's peak */
    assert(g_ram[noise] == 0x60u || g_ram[noise] == 0xA0u);
    assert(g_ram[SAT_AUDIO_FX_PERIODIC] == 0x60u && g_ram[SAT_AUDIO_FX_PERIODIC + 1u] == 0xA0u);

    /* White noise: the SN76489's 16-bit register from $8000, taps 0 and 3, a period of 57,337. */
    for (uint32_t i = 0, r = 0x8000u; i < 57337u; i++) {
        r = r >> 1 | ((r ^ r >> 3) & 1u) << 15;
        assert(g_ram[noise + i] == ((r & 1u) != 0u ? 0x60u : 0xA0u));
    }
    /* What each slot plays before any write: control, SA, LSA, LEA, TL, LFO, ISEL and send. */
    for (unsigned k = 0; k < 8u; k++) {
        const bool fm = k < 4u;
        const unsigned at = fm ? 2u + 6u * k : SAT_AUDIO_PSG_SLOT0 + k - 4u;
        const uint32_t sa = fm ? SAT_AUDIO_FX_SINE : k == 7u ? noise : SAT_AUDIO_PSG_SQUARE;
        const unsigned control = fm ? 0x0020u : k == 7u ? 0x0830u : 0x0820u; /* loop; KYONB, and 8 bits for the noise */
        assert((slot_reg(at, 0x00u) & ~0x1000u) == (control | sa >> 16) && slot_reg(at, 0x02u) == (uint16_t)sa);
        assert(slot_reg(at, 0x04u) == 0u && slot_reg(at, 0x06u) == (fm ? 1024u : k == 7u ? SAT_AUDIO_FX_NOISE_BYTES : SAT_AUDIO_PSG_SQUARE_N));
        assert(slot_reg(at, 0x0Cu) == 0xFFu && slot_reg(at, 0x12u) == 0u && slot_reg(at, 0x14u) == 0u);
        assert(slot_reg(at, 0x16u) == (fm ? 0u : 0xA000u)); /* a carrier's send comes with its key */
        assert(fm || (slot_reg(at, 0x08u) == 0x1Fu && slot_reg(at, 0x0Au) == 0x1Fu)); /* a tone's level is its TL alone */
    }
    static const struct { unsigned at; int value; } k_sine[] = { /* 32,767 sin(2 pi n / 1,024) */
        { 0u, 0 }, { 85u, 16336 }, { 128u, 23170 }, { 171u, 28410 }, { 256u, 32767 }, { 384u, 23170 },
        { 512u, 0 }, { 640u, -23170 }, { 768u, -32767 }, { 1023u, -201 } };
    for (unsigned k = 0; k < sizeof k_sine / sizeof k_sine[0]; k++) {
        const int d1 = (int16_t)rec_ram_read16(NULL, SAT_AUDIO_FX_SINE + 2u * k_sine[k].at) - k_sine[k].value;
        assert(d1 >= -20 && d1 <= 20);
    }

    ym_scsp_flush(&s, 0u); /* a frame before the driver's first write: the tones stay silent */
    for (unsigned k = 0; k < 4u; k++) {
        assert(slot_reg(SAT_AUDIO_PSG_SLOT0 + k, 0x0Cu) == 0xFFu);
    }

    /* An effect on YM channel 3 (part 1, channel index 2), and key-ons on
     * channels 1 and 4, which the stream plays: only slots 2 + 6k key on. */
    g_touched = 0u;
    ym(&s, 0xB2u, 0x07u);              /* algorithm 7: four carriers */
    for (unsigned op = 0; op < 4u; op++) {
        ym(&s, (uint8_t)(0x42u + 4u * op), 0x10u); /* TL */
        ym(&s, (uint8_t)(0x52u + 4u * op), 0x1Fu); /* AR */
    }
    ym(&s, 0xA6u, 0x22u);
    ym(&s, 0xA2u, 0x69u);
    ym(&s, 0x28u, 0xF2u);
    ym(&s, 0x28u, 0xF0u);
    ym(&s, 0x28u, 0xF4u);
    ym_scsp_flush(&s, 0u);
    assert((g_touched & ~mine) == 0u);
    for (unsigned k = 0; k < 4u; k++) {
        assert((slot_reg(2u + 6u * k, 0x00u) & 0x0800u) != 0u); /* KYONB */
        assert((slot_reg(2u + 6u * k, 0x16u) >> 13) != 0u);    /* a carrier's send */
    }
    assert(g_waits == 0u); /* no key-off came first: no wait */

    /* A re-key: key-off, a sample's wait, then key-on. */
    ym(&s, 0x28u, 0x02u);
    ym(&s, 0x28u, 0xF2u);
    ym_scsp_flush(&s, 0u);
    assert(g_waits == 1u);

    /* White noise on slot 31: its SA's top bits go in the control word. */
    g_touched = 0u;
    ym_scsp_psg_write(&s, 0xE4u);
    ym_scsp_psg_write(&s, 0xF0u);
    ym_scsp_flush(&s, 0u);
    assert((g_touched & ~mine) == 0u);
    const unsigned n = SAT_AUDIO_PSG_SLOT0 + 3u;
    assert(slot_reg(n, 0x02u) == (uint16_t)noise);
    assert((slot_reg(n, 0x00u) & 0xFu) == (noise >> 16));
    assert((slot_reg(n, 0x00u) & 0x0800u) != 0u);
    ym_scsp_psg_write(&s, 0xE0u); /* periodic */
    ym_scsp_flush(&s, 0u);
    assert(slot_reg(n, 0x02u) == SAT_AUDIO_FX_PERIODIC && slot_reg(n, 0x06u) == 16u && (slot_reg(n, 0x00u) & 0xFu) == 0u);
    printf("ym_scsp direct: own slots only, noise SA %05X\n", (unsigned)noise);
    return 0;
}
