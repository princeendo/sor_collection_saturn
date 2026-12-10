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
    ym_scsp_init_direct(&s, &io, &d);
    const uint32_t mine = (1u << 2) | (1u << 8) | (1u << 14) | (1u << 20) | (0xFu << SAT_AUDIO_PSG_SLOT0);
    assert(g_touched == mine);
    assert(rec_ram_read16(NULL, SAT_AUDIO_FX_SINE + 2u * 256u) > 0x7000u); /* the sine's peak */
    assert(g_ram[noise] == 0x60u || g_ram[noise] == 0xA0u);
    assert(g_ram[SAT_AUDIO_FX_PERIODIC] == 0x60u && g_ram[SAT_AUDIO_FX_PERIODIC + 1u] == 0xA0u);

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
    printf("ym_scsp direct: own slots only, noise SA %05X\n", (unsigned)noise);
    return 0;
}
