/*
 * SoR2's sound driver entries (sor2_snd.h). $040000 and $040004 are the
 * two per-frame entries the VBlank handler calls; each runs channel
 * routines on the channel blocks at $FFA014 + $A0 * n with the header at
 * $FFA000 and restores every register, so only work RAM and the device
 * traffic are reproduced (sor2_snd_int.h).
 */
#include "sor2_snd.h"

#include "sor2_game.h"
#include "sor2_snd_int.h"

sor2_snd_io_t sor2_snd_io;

void sor2_snd_set_io(const sor2_snd_io_t *io) { sor2_snd_io = *io; }

enum {
    SAMPLE_BLOCK = 0x00FFA514u,
    Z80_FLAG = 0x1FF6u, /* zero: the Z80 has no sample playing */
};

/*
 * @routine $040000: unless the driver is paused (bit 0 of $FFA00C): the
 * five music FM channels (YM2612 channels 1-3 on part 1, 4-5 on part 2),
 * the sample channel, the three music PSG channels; then, with the Z80 bus
 * held, the sample channel's mute (+$19) cleared when the Z80's $1FF6 is 0.
 */
void sor2_snd_frame(void) {
    static const uint32_t FM_BLOCKS[5] = { 0x00FFA014u, 0x00FFA0B4u, 0x00FFA154u, 0x00FFA3D4u, 0x00FFA474u };
    snd_ch_t c = { 0u, 0u, 0u, 0u, 0u };
    if ((snd_hdr(0x0Cu) & 0x01u) == 0u) {
        for (uint32_t n = 0u; n < 5u; n++) {
            if (n == 3u) {
                c.part = 2u;
                c.d7 = 4u;
            }
            c.a6 = FM_BLOCKS[n];
            snd_fm_channel(&c);
            if (n != 2u) c.d7 = (c.d7 & 0xFFFF0000u) | (uint16_t)(c.d7 + 1u);
        }
        c.a6 = SAMPLE_BLOCK;
        snd_dac_channel(&c);
        c.d7 = 0u;
        for (uint32_t n = 0u; n < 3u; n++) {
            snd_d7_b(&c, (uint8_t)(0x80u + 0x20u * n));
            c.a6 = 0x00FFA1F4u + 0xA0u * n;
            snd_psg_channel(&c);
        }
    }
    if (sor2_snd_io.z80_r8(sor2_snd_io.ctx, Z80_FLAG) == 0u) sor2_w8(SAMPLE_BLOCK + 0x19u, 0x00u);
}

/* @routine $040004: the effect channels: FM ($FFA5B4, $FFA654) and PSG ($FFA6F4, $FFA794). */
void sor2_snd_effects(void) {
    snd_ch_t c = { 0x00FFA5B4u, 0u, 0x80000001u, 0u, 0u };
    snd_fm_channel(&c);
    c.d7 = (c.d7 & 0xFFFF0000u) | (uint16_t)(c.d7 + 1u);
    c.a6 = 0x00FFA654u;
    snd_fm_channel(&c);
    c.d7 = 0x800000A0u;
    c.a6 = 0x00FFA6F4u;
    snd_psg_channel(&c);
    snd_d7_b(&c, 0xC0u);
    c.a6 = 0x00FFA794u;
    snd_psg_channel(&c);
}

/* shortcut: empty until step 2 lifts them; the host A/B fails on any enabled entry. */
void sor2_snd_request(uint16_t request) { (void)request; }
void sor2_snd_reset(void) {}
