/*
 * The sound driver's sample channel (sor2_snd_int.h): $04262E for one
 * frame with A6 = $FFA514, A3 = YM2612 part 2 (c->part 2) and D7 = 6 (FM
 * channel 6, whose DAC the Z80 plays), and its own sequence commands.
 *
 * A note is a sample number (+$0A) and a length. A new note asks the Z80
 * for the sample: unless an effect has the port, the note is tied, faded
 * past $20 or muted (+$19), $80 + the instrument (+$14) goes to Z80 RAM
 * $1FFF with the Z80 bus held.
 */
#include "sor2_snd_int.h"

enum {
    DAC_COMMANDS = 0x0004285Au, /* word offsets from here, $F0-$FF */
    DAC_EXTENDED = 0x0004288Eu, /* word offsets from here, $F0-$F5 */
    Z80_SAMPLE = 0x1FFFu,
};

/* @routine $04289A: a zero byte: a sub-sequence's return (+$22) unless none or the header's bit 4; else off. */
static void dac_sequence_end(snd_ch_t *c) {
    const uint32_t back = sor2_r32(c->a6 + 0x22u);
    if (back != 0u && (snd_hdr(0x0Cu) & 0x10u) == 0u) {
        c->a0 = back;
        return;
    }
    (void)snd_bset(c->a6, 0x10u);
}

void snd_dac_cmd(snd_ch_t *c, uint32_t target) {
    switch (target) {
    case 0x04287Au: { /* @routine $04287A ($FF): extended commands through the table at $04288E */
        const uint8_t sub = snd_rd8(c->a0);
        c->a0 += 1u;
        snd_command(c, DAC_EXTENDED, sub);
        break;
    }
    case 0x0428B6u: { /* @routine $0428B6 ($FA): a register and its value to YM2612 part 1 */
        const uint8_t reg = snd_rd8(c->a0);
        const uint8_t val = snd_rd8(c->a0 + 1u);
        c->a0 += 2u;
        snd_d0_b(c, reg);
        if (!snd_masked(c)) snd_ym_write(0u, reg, val);
        break;
    }
    default:
        sor2_outside_slice(target);
        break;
    }
}

/* $042652: the sequence when the note has ended. False when a command turned the channel off. */
static bool dac_sequence(snd_ch_t *c) {
    const uint32_t a6 = c->a6;
    sor2_w8(a6, (uint8_t)(sor2_r8(a6) & 0xF0u));
    uint8_t d2;
    for (;;) {
        c->a0 = sor2_r32(a6 + 0x02u);
        d2 = snd_rd8(c->a0);
        c->a0 += 1u;
        if (d2 >= 0xF0u) {
            snd_command(c, DAC_COMMANDS, d2);
        } else if (d2 == 0u) {
            dac_sequence_end(c);
        } else {
            break;
        }
        /* $042844 */
        sor2_w32(a6 + 0x02u, c->a0);
        if ((sor2_r8(a6) & 0x10u) != 0u) return false;
    }
    if ((d2 & 0x80u) == 0u) {
        /* $04267A: a sample, then its length */
        (void)snd_bclr(a6, 0x08u);
        (void)snd_bset(a6, 0x04u);
        c->d0 = snd_rd8(c->a0);
        c->a0 += 1u;
        sor2_w16(a6 + 0x0Au, (uint16_t)c->d0);
        sor2_w8(a6 + 0x06u, d2);
        const uint8_t gate = sor2_r8(a6 + 0x18u);
        sor2_w8(a6 + 0x07u, d2 > gate ? (uint8_t)(d2 - gate) : 0x01u);
        sor2_w32(a6 + 0x02u, c->a0);
        (void)snd_bset(a6 + 0x01u, 0x20u);
    } else {
        /* $0426B4: a rest */
        d2 &= 0x7Fu;
        (void)snd_bset(a6, 0x08u);
        (void)snd_bclr(a6, 0x04u);
        sor2_w8(a6 + 0x06u, d2);
        sor2_w8(a6 + 0x07u, d2);
        sor2_w32(a6 + 0x02u, c->a0);
    }
    return true;
}

/* @routine $04262E */
void snd_dac_channel(snd_ch_t *c) {
    const uint32_t a6 = c->a6;
    sor2_w8(SND_HDR + 0x12u, (uint8_t)c->d7);
    if ((sor2_r8(a6) & 0x10u) != 0u) return;
    if ((c->d7 & 4u) != 0u) snd_d7_b(c, (uint8_t)((uint8_t)c->d7 - 4u));
    (void)snd_dec8(a6 + 0x07u); /* the gate: counted, never read here */
    if (snd_dec8(a6 + 0x06u) == 0u && !dac_sequence(c)) return;
    if (snd_fade(c)) {
        sor2_w8(a6 + 0x71u, snd_hdr(0x0Au));
        (void)snd_bset(a6 + 0x01u, 0x02u);
    }
    /* $042760 */
    if (snd_bclr(a6 + 0x01u, 0x04u)) {
        const uint8_t pan = snd_ror8(sor2_r8(a6 + 0x17u), 2u);
        if (!snd_masked(c)) snd_ym_write(c->part, (uint8_t)((uint8_t)c->d7 + 0xB4u), pan);
    }
    if (snd_bclr(a6 + 0x01u, 0x20u) && !snd_masked(c) && (sor2_r8(a6) & 0x02u) == 0u &&
        ((sor2_r8(a6 + 0x01u) & 0x08u) == 0u || sor2_r8(a6 + 0x70u) < 0x20u) && sor2_r8(a6 + 0x19u) == 0u) {
        sor2_snd_io.z80_w8(sor2_snd_io.ctx, Z80_SAMPLE, (uint8_t)(sor2_r8(a6 + 0x14u) + 0x80u));
    }
    snd_d7_b(c, snd_hdr(0x12u));
}
