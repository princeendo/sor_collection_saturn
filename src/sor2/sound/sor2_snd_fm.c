/*
 * The sound driver's FM channels (sor2_snd_int.h): $040E46 for one channel
 * and one frame, with the instrument load, the total levels, the operator
 * release and the end of a sequence it reaches; and $040D80, the Z80
 * program load.
 *
 * A6 is the channel block, D7 the channel (0-2, 4-5; bit 31 on an effect
 * channel), A3 its YM2612 part (c->part), A4 part 1 (port 0, where $22,
 * $27 and $28 go). Bit 2 of D7 selects part 2: the routine works with
 * D7.W - 4 and restores D7.B from the header (+$12) when it returns.
 */
#include <stddef.h>

#include "sor2_snd_int.h"

enum {
    FM_COMMANDS = 0x00041B74u, /* word offsets from here, $F0-$FF */
    FREQUENCIES = 0x0004293Eu, /* 12 words */
    ATTENUATION = 0x0004291Au, /* volume ($00-$13) to attenuation */
    CARRIERS = 0x00041A88u,    /* carrier operators per algorithm */
    Z80_PROGRAM = 0x000559C2u,
};

/*
 * @routine $040D80: the Z80's $2000 bytes from the cartridge; leaves D0.W =
 * $FFFF (DBRA). CORE does not pack them (the Saturn has no Z80; High WRAM
 * plan, M2.3-audio), so with no pack holding them the copy is not made.
 */
void sor2_snd_z80_load(void) {
    const uint8_t *p = sor2_data_or_null(Z80_PROGRAM, 0x2000u);
    if (p == NULL) return;
    for (uint16_t i = 0u; i < 0x2000u; i++) sor2_snd_io.z80_w8(sor2_snd_io.ctx, i, p[i]);
}

/* A key off: register $28 = the channel ($FFA012) to part 1. */
static void key_off(void) { snd_ym_write(0u, 0x28u, snd_hdr(0x12u)); }

/* @routine $041646 */
void snd_fm_release(snd_ch_t *c) {
    for (uint32_t k = 0u; k < 4u; k++) snd_ym_write(c->part, (uint8_t)(c->d7 + 0x80u + 4u * k), 0xFFu);
    c->d0 = 0x0000FFFFu; /* MOVEQ #3,D0; DBRA */
}

/*
 * @routine $041A9A: the total levels of the four operators ($40 + channel,
 * step 4) from the instrument (+$10, its bytes 4-7); a carrier (by the
 * algorithm in +$19) gets D0.B + header +$00 (+ the fade +$70 with bit 3
 * of +$01), $7F when it overflows or reaches bit 7.
 */
void snd_fm_volume(snd_ch_t *c) {
    const uint32_t a6 = c->a6;
    if (snd_masked(c)) return;
    uint32_t a1 = sor2_r32(a6 + 0x10u) + 4u;
    uint8_t carriers = snd_ror8(sor2_data(CARRIERS + (sor2_r8(a6 + 0x19u) & 7u), 1u)[0], 3u);
    uint8_t reg = (uint8_t)(0x40u + (uint8_t)c->d7);
    for (uint32_t n = 0u; n < 4u; n++) {
        uint8_t v = snd_rd8(a1);
        a1 += 1u;
        if ((carriers & 0x01u) != 0u) {
            unsigned sum = (unsigned)(uint8_t)c->d0 + snd_hdr(0x00u);
            v = (uint8_t)sum;
            bool full = sum > 0xFFu || (v & 0x80u) != 0u;
            if (!full && (sor2_r8(a6 + 0x01u) & 0x08u) != 0u) {
                sum = (unsigned)v + sor2_r8(a6 + 0x70u);
                v = (uint8_t)sum;
                full = sum > 0xFFu || (v & 0x80u) != 0u;
            }
            if (full) v = 0x7Fu;
        }
        snd_ym_write(c->part, reg, v);
        reg = (uint8_t)(reg + 4u);
        carriers = (uint8_t)((carriers << 1) | (carriers >> 7)); /* ROL.B #1 */
    }
}

/*
 * @routine $041CA4: a zero byte in the sequence. A sub-sequence's return
 * (+$22) continues there (A0) on an effect channel, or on a music channel
 * unless bit 4 of the header's +$0C. Otherwise the channel is keyed off
 * and turned off; an effect channel also releases its operators, hands the
 * port back to the music channel under it (A6 - $500: unmasked, instrument
 * and frequency rewritten), clears its request slot ($FFA00D + D7.W - 1)
 * and, on channel 3, puts register $27 back to $0F.
 */
void snd_fm_sequence_end(snd_ch_t *c) {
    const uint32_t a6 = c->a6;
    const uint32_t back = sor2_r32(a6 + 0x22u);
    if (back != 0u && (snd_effect(c) || (snd_hdr(0x0Cu) & 0x10u) == 0u)) {
        c->a0 = back;
        return;
    }
    if (!snd_masked(c)) key_off();
    (void)snd_bset(a6, 0x10u);
    sor2_w8(a6 + 0x1Au, 0x00u);
    if (!snd_effect(c)) return;
    snd_fm_release(c);
    const uint32_t music = a6 - 0x500u;
    (void)snd_bclr(music + 0x01u, 0x40u);
    (void)snd_bset(music + 0x01u, 0x01u);
    (void)snd_bset(music + 0x01u, 0x80u);
    snd_d0_w(c, (uint16_t)((uint16_t)c->d7 - 1u));
    sor2_w8(SND_HDR + 0x0Du + (uint32_t)(int32_t)(int16_t)(uint16_t)c->d0, 0x00u);
    snd_d0_b(c, (uint8_t)((uint8_t)c->d7 & 3u));
    if ((uint8_t)c->d0 == 2u) snd_ym_write(0u, 0x27u, 0x0Fu);
}

/* $040E5C: the gate (+$07) counted down; at zero an untied note is released. */
static void fm_gate(snd_ch_t *c) {
    const uint32_t a6 = c->a6;
    if (snd_dec8(a6 + 0x07u) != 0u) return;
    if ((sor2_r8(a6) & 0x02u) != 0u) return;
    (void)snd_bclr(a6, 0x04u);
    if ((sor2_r8(a6 + 0x74u) & 0x20u) != 0u) {
        /* The carriers from the release volume instead of a key off. */
        const uint8_t v = (uint8_t)((uint8_t)(sor2_r8(a6 + 0x16u) + sor2_r8(a6 + 0x73u)) >> 1);
        c->d0 = sor2_data(ATTENUATION + v, 1u)[0];
        snd_fm_volume(c);
    } else if (!snd_masked(c)) {
        key_off();
    }
}

/*
 * $040F00: the sequence when the note has ended: commands and zero bytes
 * until a note or a rest. False when a command turned the channel off (the
 * routine then returns, $041B6A).
 */
static bool fm_sequence(snd_ch_t *c) {
    const uint32_t a6 = c->a6;
    sor2_w8(a6, (uint8_t)(sor2_r8(a6) & 0xF2u));
    uint8_t d2;
    for (;;) {
        c->a0 = sor2_r32(a6 + 0x02u);
        d2 = snd_rd8(c->a0);
        c->a0 += 1u;
        if (d2 >= 0xF0u) {
            snd_command(c, FM_COMMANDS, d2);
        } else if (d2 == 0u) {
            snd_fm_sequence_end(c);
        } else {
            break;
        }
        /* $041B5A */
        sor2_w32(a6 + 0x02u, c->a0);
        if ((sor2_r8(a6) & 0x10u) != 0u) return false;
    }
    if ((d2 & 0x80u) == 0u) {
        /* $040F28: a note, then its length */
        (void)snd_bset(a6, 0x04u);
        c->d0 = snd_rd8(c->a0);
        c->a0 += 1u;
        sor2_w8(a6 + 0x76u, sor2_r8(a6 + 0x77u));
        sor2_w8(a6 + 0x77u, (uint8_t)c->d0);
        if (sor2_r8(a6 + 0x76u) != sor2_r8(a6 + 0x77u) || (sor2_r8(a6) & 0x02u) == 0u) snd_mod_reset(c);
        const uint16_t d3 = (uint16_t)c->d0;
        c->d0 = (c->d0 & 0x0Fu) * 2u;
        uint16_t d1 = sor2_be16(sor2_data(FREQUENCIES + c->d0, 2u));
        d1 = (uint16_t)(d1 | (uint16_t)((d3 & 0xF0u) << 7)); /* the octave in bits 11-13 */
        sor2_w16(a6 + 0x0Au, d1);
        sor2_w8(a6 + 0x06u, d2);
        const uint8_t gate = sor2_r8(a6 + 0x18u);
        sor2_w8(a6 + 0x07u, d2 > gate ? (uint8_t)(d2 - gate) : 0x01u);
        (void)snd_bset(a6 + 0x01u, 0x20u);
        if ((sor2_r8(a6 + 0x74u) & 0x20u) != 0u) (void)snd_bset(a6 + 0x01u, 0x02u);
    } else {
        /* $040F9E: a rest */
        d2 &= 0x7Fu;
        if ((sor2_r8(a6) & 0x02u) == 0u) {
            const uint8_t f74 = sor2_r8(a6 + 0x74u);
            if ((f74 & 0x10u) != 0u || (f74 & 0x20u) == 0u) {
                if (!snd_masked(c)) key_off();
                sor2_w16(a6 + 0x08u, 0xFFFFu);
            }
            (void)snd_bclr(a6, 0x04u);
            (void)snd_bset(a6, 0x08u);
        }
        sor2_w8(a6 + 0x06u, d2);
        sor2_w8(a6 + 0x07u, d2);
    }
    /* $041034: a tie ($FD after the note) holds the next one */
    if (snd_bclr(a6, 0x02u)) (void)snd_bset(a6, 0x01u);
    if (snd_rd8(c->a0) == 0xFDu) {
        (void)snd_bset(a6, 0x02u);
        c->a0 += 1u;
    }
    sor2_w32(a6 + 0x02u, c->a0);
    return true;
}

/*
 * @inside $0416B0: the instrument (+$14, 25 bytes each from the table at
 * +$0C, its address kept in +$10) written to the channel: the operators
 * released first, then DT/MUL ($30), the rates ($50-$8C), the algorithm
 * and feedback ($B0, kept in +$19); the panning and the volume asked for.
 */
static void fm_instrument(snd_ch_t *c) {
    const uint32_t a6 = c->a6;
    const uint8_t f74 = sor2_r8(a6 + 0x74u);
    if ((f74 & 0x20u) != 0u && (f74 & 0x10u) == 0u) key_off();
    snd_fm_release(c);
    const uint16_t d1 = (uint16_t)(sor2_r8(a6 + 0x14u) * 25u);
    uint32_t a0 = sor2_r32(a6 + 0x0Cu) + (uint32_t)(int32_t)(int16_t)d1;
    sor2_w32(a6 + 0x10u, a0);
    /* @inside $041740 */
    const uint8_t ch = (uint8_t)c->d7;
    for (uint32_t k = 0u; k < 4u; k++) snd_ym_write(c->part, (uint8_t)(ch + 0x30u + 4u * k), snd_rd8(a0 + k));
    a0 += 8u; /* past the total levels ($041A9A writes them) */
    for (uint32_t k = 0u; k < 16u; k++) snd_ym_write(c->part, (uint8_t)(ch + 0x50u + 4u * k), snd_rd8(a0 + k));
    a0 += 16u;
    const uint8_t alg = snd_rd8(a0);
    sor2_w8(a6 + 0x19u, alg);
    snd_ym_write(c->part, (uint8_t)(ch + 0xB0u), alg);
    sor2_w8(a6 + 0x01u, (uint8_t)(sor2_r8(a6 + 0x01u) | 0x06u));
}

/* $041A14: the panning (+$17 rotated right 2) with the AMS/FMS (+$1B) to $B4 + channel. */
static void fm_pan(snd_ch_t *c) {
    const uint8_t v = (uint8_t)(snd_ror8(sor2_r8(c->a6 + 0x17u), 2u) | sor2_r8(c->a6 + 0x1Bu));
    if (!snd_masked(c)) snd_ym_write(c->part, (uint8_t)((uint8_t)c->d7 + 0xB4u), v);
}

/* $041996: the registers queued by command $FA (+$90, +$7A pairs); kept while the port is masked. */
static void fm_queue(snd_ch_t *c) {
    const uint32_t a6 = c->a6;
    if (snd_masked(c)) {
        (void)snd_bset(a6, 0x80u);
        return;
    }
    uint16_t n = (uint16_t)(sor2_r16(a6 + 0x7Au) - 1u);
    uint32_t a1 = a6 + 0x90u;
    do { /* DBRA: a count of 0 runs $10000 times, as the original */
        const uint8_t reg = sor2_r8(a1);
        const uint8_t val = sor2_r8(a1 + 1u);
        a1 += 2u;
        snd_ym_write(c->part, reg, val);
    } while (n-- != 0u);
    sor2_w16(a6 + 0x7Au, 0x0000u);
}

/*
 * $04111C: the frequency (+$0A, the detune +$20, the modulation +$7C) when
 * it changed from +$08: to $A4/$A0 + channel, or on channel 3 in its
 * special mode (+$1A) four operator frequencies offset by +$1C-$1F.
 */
static void fm_frequency(snd_ch_t *c) {
    static const uint8_t SPECIAL[4][2] = { { 0xA6u, 0xA2u }, { 0xACu, 0xA8u }, { 0xAEu, 0xAAu }, { 0xADu, 0xA9u } };
    const uint32_t a6 = c->a6;
    const uint16_t f = (uint16_t)(sor2_r16(a6 + 0x0Au) + sor2_r16(a6 + 0x20u) + sor2_r16(a6 + 0x7Cu));
    snd_d0_w(c, f);
    if (f == sor2_r16(a6 + 0x08u)) return;
    sor2_w16(a6 + 0x08u, f);
    if (snd_masked(c)) return;
    if (sor2_r8(a6 + 0x1Au) != 0u && ((uint8_t)c->d7 & 3u) == 2u) {
        for (uint32_t i = 0u; i < 4u; i++) {
            const uint16_t v = (uint16_t)(f + sor2_r8(a6 + 0x1Cu + i));
            snd_ym_write(c->part, SPECIAL[i][0], (uint8_t)(v >> 8));
            snd_ym_write(c->part, SPECIAL[i][1], (uint8_t)v);
        }
        return;
    }
    snd_d0_w(c, (uint16_t)((f << 8) | (f >> 8))); /* ROR.W #8 */
    snd_ym_write(c->part, (uint8_t)((uint8_t)c->d7 + 0xA4u), (uint8_t)(f >> 8));
    snd_ym_write(c->part, (uint8_t)((uint8_t)c->d7 + 0xA0u), (uint8_t)f);
}

/* $041564: a new note's key on (after a key off when bit 5 of +$74 and not tied). */
static void fm_key_on(snd_ch_t *c) {
    const uint32_t a6 = c->a6;
    const uint8_t on = (uint8_t)(snd_hdr(0x12u) | 0xF0u);
    if ((sor2_r8(a6 + 0x74u) & 0x20u) != 0u) {
        if ((sor2_r8(a6) & 0x01u) != 0u) return;
        if (!snd_masked(c)) key_off();
    }
    if (!snd_masked(c)) snd_ym_write(0u, 0x28u, on);
}

/*
 * @routine $040E46: one FM channel for one frame. Unless the channel is off
 * (bit 4 of +$00): the gate and the note counted down, the sequence read
 * when the note ends, the modulation and (music) the fade stepped, then
 * what the flags of +$01 and +$00 ask for written: the instrument, the
 * panning, the volume, the queued registers, the frequency, register $27
 * (+$1A, every frame) and the key on.
 */
void snd_fm_channel(snd_ch_t *c) {
    const uint32_t a6 = c->a6;
    sor2_w8(SND_HDR + 0x12u, (uint8_t)c->d7);
    if ((sor2_r8(a6) & 0x10u) != 0u) return;
    if ((c->d7 & 4u) != 0u) c->d7 = (c->d7 & 0xFFFF0000u) | (uint16_t)(c->d7 - 4u);
    fm_gate(c);
    if (snd_dec8(a6 + 0x06u) == 0u && !fm_sequence(c)) {
        snd_d7_b(c, snd_hdr(0x12u));
        return;
    }
    snd_mod_step(c);
    if (!snd_effect(c) && snd_fade(c)) {
        sor2_w8(a6 + 0x71u, snd_hdr(0x0Au));
        (void)snd_bset(a6 + 0x01u, 0x02u);
    }
    /* $0410F4 */
    if (snd_bclr(a6 + 0x01u, 0x01u)) {
        if (!snd_masked(c)) fm_instrument(c);
        /* $041984: a request while masked keeps D0 as the frequency, so it is rewritten later */
        if (snd_bclr(a6 + 0x01u, 0x80u)) sor2_w16(a6 + 0x08u, (uint16_t)c->d0);
    }
    if (snd_bclr(a6 + 0x01u, 0x04u)) fm_pan(c);
    if (snd_bclr(a6 + 0x01u, 0x02u)) {
        snd_d0_b(c, sor2_r8(a6 + 0x15u));
        snd_fm_volume(c);
    }
    if (snd_bclr(a6, 0x80u)) fm_queue(c);
    fm_frequency(c);
    snd_ym_write(0u, 0x27u, sor2_r8(a6 + 0x1Au));
    if (snd_bclr(a6 + 0x01u, 0x20u)) fm_key_on(c);
    snd_d7_b(c, snd_hdr(0x12u));
}
