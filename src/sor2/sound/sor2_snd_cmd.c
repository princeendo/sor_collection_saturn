/*
 * The sound driver's shared channel routines (sor2_snd_int.h): the pitch
 * modulation, the music fade, and the sequence commands $F0-$FF the
 * channel types' tables share, with their dispatch.
 *
 * Channel block fields used here (A6):
 *   +$00 byte  bit 6: modulation on; +$01 byte: requests (bit 0 the
 *              instrument, 1 the volume, 2 the panning)
 *   +$14 instrument, +$15 attenuation, +$16 volume, +$17 panning, +$18 gate
 *   +$20 word  detune; +$22 long: a sub-sequence's return
 *   +$27 byte  loop depth; +$28 bytes: loop counters; +$30 longs: loop
 *              starts; +$50 longs: loop exits
 *   +$70-$72   the fade's level, wait and step
 *   +$7C word  modulation offset; +$7E/$7F delay and period; +$80 steps,
 *              +$82 step; +$84/$85/$86/$88 their running copies
 */
#include "sor2_snd_int.h"

enum {
    ATTENUATION = 0x0004291Au,
    MODULATION = 0x00041E88u, /* word offsets from here, 7 entries */
    FM_EXTENDED = 0x00041BA8u, /* word offsets from here, $F0-$F5 */
};

/* @routine $040DE4: restart the modulation from its parameters. */
void snd_mod_reset(snd_ch_t *c) {
    const uint32_t a6 = c->a6;
    sor2_w8(a6 + 0x84u, sor2_r8(a6 + 0x7Eu));
    sor2_w8(a6 + 0x85u, sor2_r8(a6 + 0x7Fu));
    sor2_w16(a6 + 0x86u, sor2_r16(a6 + 0x82u));
    sor2_w16(a6 + 0x88u, (uint16_t)(sor2_r16(a6 + 0x80u) >> 1));
    sor2_w16(a6 + 0x7Cu, 0x0000u);
}

/*
 * @routine $040E08: one modulation step when bit 6 of +$00 is set: wait
 * out the delay +$84, then every +$7F frames add the step +$86 to the
 * offset +$7C, reversing the step every +$80 steps.
 */
void snd_mod_step(snd_ch_t *c) {
    const uint32_t a6 = c->a6;
    if ((sor2_r8(a6) & 0x40u) == 0u) return;
    if (sor2_r8(a6 + 0x84u) != 0u) {
        (void)snd_dec8(a6 + 0x84u);
        return;
    }
    if (snd_dec8(a6 + 0x85u) != 0u) return;
    sor2_w8(a6 + 0x85u, sor2_r8(a6 + 0x7Fu));
    if (sor2_r16(a6 + 0x88u) == 0u) {
        sor2_w16(a6 + 0x86u, (uint16_t)(0u - sor2_r16(a6 + 0x86u)));
        sor2_w16(a6 + 0x88u, sor2_r16(a6 + 0x80u));
    }
    sor2_w16(a6 + 0x88u, (uint16_t)(sor2_r16(a6 + 0x88u) - 1u));
    const uint16_t step = sor2_r16(a6 + 0x86u);
    snd_d0_w(c, step);
    sor2_w16(a6 + 0x7Cu, (uint16_t)(sor2_r16(a6 + 0x7Cu) + step));
}

/* @routine $041F00: a pitch amount scaled for a PSG channel (D7.B >= $80): MULS #$10A; ASR.L #8. */
uint32_t snd_psg_scale(const snd_ch_t *c, uint32_t d0) {
    if ((uint8_t)c->d7 < 0x80u) return d0;
    const int32_t scaled = (int32_t)(int16_t)(uint16_t)d0 * 0x10A;
    return (uint32_t)(scaled >> 8);
}

bool snd_fade(snd_ch_t *c) {
    const uint32_t a6 = c->a6;
    if ((snd_hdr(0x0Cu) & 0x04u) != 0u) {
        /* fade in: down by +$72 every +$71 frames until the header's level */
        if (snd_dec8(a6 + 0x71u) != 0u) return false;
        snd_d0_b(c, sor2_r8(a6 + 0x72u));
        sor2_w8(a6 + 0x70u, (uint8_t)(sor2_r8(a6 + 0x70u) - (uint8_t)c->d0));
        snd_d0_b(c, snd_hdr(0x09u));
        if ((uint8_t)c->d0 == sor2_r8(a6 + 0x70u)) {
            (void)snd_bclr(SND_HDR + 0x0Cu, 0x08u);
            (void)snd_bclr(SND_HDR + 0x0Cu, 0x04u);
        }
        return true;
    }
    if ((snd_hdr(0x0Cu) & 0x02u) == 0u) return false;
    /* fade out: up from 0 by the header's step; at its level the channel stops unless held (bit 3) */
    if (!snd_bset(a6 + 0x01u, 0x08u)) {
        sor2_w8(a6 + 0x70u, 0x00u);
        sor2_w8(a6 + 0x72u, snd_hdr(0x08u));
        sor2_w8(a6 + 0x71u, snd_hdr(0x0Au));
    }
    if (snd_dec8(a6 + 0x71u) != 0u) return false;
    snd_d0_b(c, sor2_r8(a6 + 0x72u));
    sor2_w8(a6 + 0x70u, (uint8_t)(sor2_r8(a6 + 0x70u) + (uint8_t)c->d0));
    snd_d0_b(c, sor2_r8(a6 + 0x70u));
    if ((uint8_t)c->d0 < snd_hdr(0x09u)) return true;
    sor2_w8(a6 + 0x70u, snd_hdr(0x09u));
    if ((snd_hdr(0x0Cu) & 0x08u) != 0u) return true;
    sor2_w32(a6 + 0x22u, 0u);
    (void)snd_bset(a6, 0x10u);
    (void)snd_bset(SND_HDR + 0x0Cu, 0x01u);
    return false;
}

void snd_command(snd_ch_t *c, uint32_t table, uint8_t op) {
    const uint32_t index = (uint32_t)(uint8_t)(op - 0xF0u) * 2u;
    const int16_t word = (int16_t)sor2_be16(sor2_data(table + index, 2u));
    snd_jsr(c, table + (uint32_t)(int32_t)word);
}

/* The next sequence byte into D0.B. */
static uint8_t next(snd_ch_t *c) {
    const uint8_t v = snd_rd8(c->a0);
    c->a0 += 1u;
    snd_d0_b(c, v);
    return v;
}

/* The word at A0, low byte first, into D0.W (MOVE.B 1(A0),D0; LSL.W #8; MOVE.B (A0),D0); A0 += 2. */
static void next_le_word(snd_ch_t *c) {
    snd_d0_w(c, (uint16_t)(snd_rd8(c->a0 + 1u) << 8 | snd_rd8(c->a0)));
    c->a0 += 2u;
}

/* $041C28: the attenuation +$15 from the table by D0.W; bit 1 of +$01 (the volume) set. */
static void attenuation(snd_ch_t *c) {
    snd_d0_b(c, sor2_data(ATTENUATION + (uint32_t)(int32_t)(int16_t)(uint16_t)c->d0, 1u)[0]);
    sor2_w8(c->a6 + 0x15u, (uint8_t)c->d0);
    (void)snd_bset(c->a6 + 0x01u, 0x02u);
}

/* The extended command $FF xx: xx through the word table at `table`. */
static void extended(snd_ch_t *c, uint32_t table) {
    const uint8_t sub = snd_rd8(c->a0);
    c->a0 += 1u;
    snd_command(c, table, sub);
}

/* $041F0E ($FC): the LFO +$8A-$8C; register $22; AMS/FMS (+$1B) with the panning to $B4 + channel. */
static void cmd_lfo(snd_ch_t *c) {
    const uint32_t a6 = c->a6;
    for (uint32_t i = 0u; i < 3u; i++) sor2_w8(a6 + 0x8Au + i, snd_rd8(c->a0 + i));
    c->a0 += 3u;
    snd_d0_b(c, (uint8_t)(sor2_r8(a6 + 0x8Au) | 0x08u));
    if (!snd_masked(c)) snd_ym_write(0u, 0x22u, (uint8_t)c->d0);
    snd_d0_b(c, (uint8_t)(sor2_r8(a6 + 0x8Bu) | (uint8_t)(sor2_r8(a6 + 0x8Cu) << 4)));
    sor2_w8(a6 + 0x1Bu, (uint8_t)c->d0);
    const uint8_t v = (uint8_t)((snd_ror8(sor2_r8(a6 + 0x17u), 2u) & 0xC0u) | (uint8_t)c->d0);
    if (!snd_masked(c)) snd_ym_write(c->part, (uint8_t)((uint8_t)c->d7 + 0xB4u), v);
}

/* $041E0C ($F6): close the loop level: the first time set its counter and its exit; back to the start while it runs. */
static void cmd_loop_end(snd_ch_t *c) {
    const uint32_t a6 = c->a6;
    c->d0 = (uint8_t)(sor2_r8(a6 + 0x27u) - 1u);
    const uint32_t d1 = (uint16_t)(c->d0 << 2);
    const uint32_t counter = a6 + 0x28u + c->d0;
    if (sor2_r8(counter) == 0u) {
        sor2_w8(counter, snd_rd8(c->a0 + 1u));
        sor2_w32(a6 + 0x50u + d1, c->a0 + 4u); /* past the operands */
    }
    const uint8_t left = snd_dec8(counter);
    if (left != 0u) {
        c->a0 = sor2_r32(a6 + 0x30u + d1);
    } else {
        c->a0 += 4u;
        (void)snd_dec8(a6 + 0x27u);
    }
}

void snd_jsr(snd_ch_t *c, uint32_t target) {
    const uint32_t a6 = c->a6;
    switch (target) {
    case 0x041B94u: /* @routine $041B94: extended commands */
        extended(c, FM_EXTENDED);
        break;
    case 0x041BB4u: /* @routine $041BB4: the release volume +$73 on */
        sor2_w8(a6 + 0x73u, next(c));
        /* @inside $041BBA */
        (void)snd_bset(a6 + 0x74u, 0x20u);
        break;
    case 0x041BC2u: /* @routine $041BC2: the release volume on (non-zero) or off */
        if (next(c) != 0u) {
            (void)snd_bset(a6 + 0x74u, 0x20u);
        } else {
            (void)snd_bclr(a6 + 0x74u, 0x20u);
            (void)snd_bset(a6 + 0x01u, 0x02u);
        }
        break;
    case 0x041BD4u: /* @routine $041BD4: bit 4 of +$74 from the next byte */
        if (next(c) != 0u) (void)snd_bset(a6 + 0x74u, 0x10u);
        else (void)snd_bclr(a6 + 0x74u, 0x10u);
        break;
    case 0x041BE8u: /* @routine $041BE8: header word +$02 from the next byte (no table entry reaches it) */
        (void)next(c);
        sor2_w16(SND_HDR + 0x02u, (uint16_t)c->d0);
        break;
    case 0x041BF0u: /* @routine $041BF0: skip one byte (no table entry reaches it) */
        (void)next(c);
        break;
    case 0x041BF4u: /* @routine $041BF4 ($F0): the instrument +$14 */
        sor2_w8(a6 + 0x14u, next(c));
        (void)snd_bset(a6 + 0x01u, 0x01u);
        break;
    case 0x041C02u: { /* @routine $041C02 ($F1): the volume: less 2 (music) or plus +$78 (effect), at most $13 */
        c->d0 = snd_rd8(c->a0);
        c->a0 += 1u;
        if (snd_effect(c)) snd_d0_b(c, (uint8_t)((uint8_t)c->d0 + sor2_r8(a6 + 0x78u)));
        else snd_d0_b(c, (uint8_t)((uint8_t)c->d0 - 2u));
        /* TST.B D0; BCC: TST clears C, so the clamp to 0 never happens */
        if ((uint8_t)c->d0 > 0x13u) c->d0 = 0x13u;
        sor2_w8(a6 + 0x16u, (uint8_t)c->d0);
        attenuation(c);
        break;
    }
    case 0x041C3Cu: /* @routine $041C3C ($F2): the detune +$20 set or added to */
        sor2_w8(a6 + 0x77u, 0x00u);
        next_le_word(c);
        c->d0 = snd_psg_scale(c, c->d0);
        if (snd_rd8(c->a0++) == 0u) sor2_w16(a6 + 0x20u, (uint16_t)c->d0);
        else sor2_w16(a6 + 0x20u, (uint16_t)(sor2_r16(a6 + 0x20u) + (uint16_t)c->d0));
        break;
    case 0x041C5Eu: /* @routine $041C5E ($F3): the gate +$18 */
        sor2_w8(a6 + 0x18u, next(c));
        break;
    case 0x041C66u: /* @routine $041C66 ($F8): the panning +$17 */
        sor2_w8(a6 + 0x17u, next(c));
        (void)snd_bset(a6 + 0x01u, 0x04u);
        break;
    case 0x041C74u: { /* @routine $041C74 ($FA): queue a register write, at most 8 */
        const uint16_t n = sor2_r16(a6 + 0x7Au);
        if (n == 8u) break;
        const uint8_t reg = next(c);
        const uint8_t val = snd_rd8(c->a0);
        c->a0 += 1u;
        const uint32_t at = a6 + 0x90u + (uint32_t)(int32_t)(int16_t)(uint16_t)(2u * n);
        sor2_w8(at, reg);
        sor2_w8(at + 1u, val);
        (void)snd_bset(a6, 0x80u);
        sor2_w16(a6 + 0x7Au, (uint16_t)(n + 1u));
        break;
    }
    case 0x041C9Cu: /* @routine $041C9C ($FD): tie the next note */
        (void)snd_bset(a6, 0x02u);
        break;
    case 0x041DC0u: { /* @routine $041DC0 ($FB): the volume changed by a signed byte, kept in 0-$13 */
        c->d0 = snd_rd8(c->a0);
        c->a0 += 1u;
        const uint8_t v = (uint8_t)(sor2_r8(a6 + 0x16u) + (uint8_t)c->d0);
        sor2_w8(a6 + 0x16u, v);
        if ((v & 0x80u) != 0u) sor2_w8(a6 + 0x16u, 0x00u);
        else if (v > 0x13u) sor2_w8(a6 + 0x16u, 0x13u);
        snd_d0_b(c, sor2_r8(a6 + 0x16u));
        attenuation(c);
        break;
    }
    case 0x041DE6u: /* @routine $041DE6: the sub-sequence return +$22 = A0 (no table entry reaches it) */
        sor2_w32(a6 + 0x22u, c->a0);
        break;
    case 0x041DECu: /* @routine $041DEC ($F5): open a loop level: counter cleared, start = A0 + 2 */
        c->a0 += 2u;
        c->d0 = sor2_r8(a6 + 0x27u);
        sor2_w8(a6 + 0x28u + c->d0, 0x00u);
        c->d0 <<= 2;
        sor2_w32(a6 + 0x30u + c->d0, c->a0);
        sor2_w8(a6 + 0x27u, (uint8_t)(sor2_r8(a6 + 0x27u) + 1u));
        break;
    case 0x041E0Cu: /* @routine $041E0C ($F6) */
        cmd_loop_end(c);
        break;
    case 0x041E50u: { /* @routine $041E50 ($FE): leave the loop level on its last pass */
        c->a0 += 2u;
        c->d0 = (uint8_t)(sor2_r8(a6 + 0x27u) - 1u);
        if (sor2_r8(a6 + 0x28u + c->d0) == 1u) {
            c->a0 = sor2_r32(a6 + 0x50u + (uint16_t)(c->d0 << 2));
            (void)snd_dec8(a6 + 0x27u);
        }
        break;
    }
    case 0x041E78u: { /* @routine $041E78 ($F4): modulation sub-commands through the table at $041E88 */
        c->d0 = (uint16_t)(snd_rd8(c->a0) * 2u);
        c->a0 += 1u;
        c->d0 = sor2_be16(sor2_data(MODULATION + c->d0, 2u));
        snd_jsr(c, MODULATION + (uint32_t)(int32_t)(int16_t)(uint16_t)c->d0);
        break;
    }
    case 0x041E96u: /* @routine $041E96: all four parameters, modulation on */
        snd_jsr(c, 0x041EB6u);
        snd_jsr(c, 0x041EC2u);
        snd_jsr(c, 0x041ED8u);
        snd_jsr(c, 0x041EF0u);
        (void)snd_bset(a6, 0x40u);
        break;
    case 0x041EA6u: /* @routine $041EA6: modulation off */
        (void)snd_bclr(a6, 0x40u);
        break;
    case 0x041EAEu: /* @routine $041EAE: modulation on */
        (void)snd_bset(a6, 0x40u);
        break;
    case 0x041EB6u: /* @routine $041EB6: the delay */
        sor2_w8(a6 + 0x7Eu, next(c));
        sor2_w8(a6 + 0x84u, (uint8_t)c->d0);
        break;
    case 0x041EC2u: /* @routine $041EC2: the period */
        sor2_w8(a6 + 0x7Fu, next(c));
        sor2_w8(a6 + 0x85u, (uint8_t)c->d0);
        break;
    case 0x041ECEu: /* @routine $041ECE: the step, the period restarted */
        snd_jsr(c, 0x041ED8u);
        sor2_w8(a6 + 0x85u, sor2_r8(a6 + 0x7Fu));
        break;
    case 0x041ED8u: /* @routine $041ED8: the step (a word, low byte first), scaled for PSG */
        c->d0 = 0u;
        next_le_word(c);
        c->d0 = snd_psg_scale(c, c->d0);
        sor2_w16(a6 + 0x82u, (uint16_t)c->d0);
        sor2_w16(a6 + 0x86u, (uint16_t)c->d0);
        break;
    case 0x041EF0u: /* @routine $041EF0: the step count */
        c->d0 = snd_rd8(c->a0);
        c->a0 += 1u;
        sor2_w16(a6 + 0x80u, (uint16_t)c->d0);
        c->d0 >>= 1;
        sor2_w16(a6 + 0x88u, (uint16_t)c->d0);
        break;
    case 0x041F0Eu: /* @routine $041F0E ($FC) */
        cmd_lfo(c);
        break;
    case 0x042002u: /* @routine $042002 ($F7): channel 3's operator offsets; its special mode on when any is set */
        for (uint32_t i = 0u; i < 4u; i++) sor2_w8(a6 + 0x1Cu + i, snd_rd8(c->a0 + i));
        c->a0 += 4u;
        if (((uint8_t)c->d7 & 3u) == 2u) sor2_w8(a6 + 0x1Au, sor2_r32(a6 + 0x1Cu) != 0u ? 0x40u : 0x00u);
        break;
    case 0x04202Eu: /* @routine $04202E: nothing (an RTS) */
        break;
    case 0x042428u: /* @routine $042428: skip one operand byte */
        (void)next(c);
        break;
    case 0x04242Cu: /* @routine $04242C: skip two */
        (void)next(c);
        (void)next(c);
        break;
    case 0x042432u: /* @routine $042432: skip three */
        for (uint32_t i = 0u; i < 3u; i++) (void)next(c);
        break;
    case 0x04243Au: /* @routine $04243A: skip four */
        for (uint32_t i = 0u; i < 4u; i++) (void)next(c);
        break;
    default:
        if (target >= 0x042030u && target < 0x04262Eu) snd_psg_cmd(c, target);
        else if (target >= 0x04262Eu && target < 0x042900u) snd_dac_cmd(c, target);
        else sor2_outside_slice(target); /* a table word for a sub-command the driver has no handler for */
        break;
    }
}
