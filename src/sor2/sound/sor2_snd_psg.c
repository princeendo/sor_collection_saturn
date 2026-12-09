/*
 * The sound driver's PSG channels (sor2_snd_int.h): $042030 for one
 * channel and one frame, its volume, envelope and frequency output, and
 * the PSG-only sequence commands.
 *
 * D7.B is the channel's latch bits ($80, $A0, $C0; bit 31 on an effect
 * channel); a channel in noise mode keeps $E0 in +$1A and works with that.
 * The header's +$12 keeps the latch bits the entry passed. Writes go to
 * the PSG (A3 = $C00011) unless an effect has the channel (bit 6 of +$01).
 */
#include "sor2_snd_int.h"

enum {
    PSG_COMMANDS = 0x000423E8u, /* word offsets from here, $F0-$FF */
    PSG_FREQUENCIES = 0x00042956u, /* 12 words */
    ENVELOPES = 0x0004296Eu,  /* 6 bytes each */
    PSG_MUSIC = 0x00FFA1F4u,  /* the music PSG blocks, $A0 apart */
};

static void psg_out(const snd_ch_t *c, uint8_t v) {
    if (!snd_masked(c)) snd_psg_write(v);
}

/* @routine $0422B4: silence: volume $F to the channel. */
static void psg_note_off(snd_ch_t *c) {
    c->d0 = 0x1Fu | (uint8_t)c->d7;
    psg_out(c, (uint8_t)c->d0);
}

/* @routine $0422C4: the attenuation +$15 (+ the fade +$70 / 8), $F at most, to the volume register. */
static void psg_volume(snd_ch_t *c) {
    const uint32_t a6 = c->a6;
    snd_d0_b(c, sor2_r8(a6 + 0x15u));
    if ((sor2_r8(a6 + 0x01u) & 0x08u) != 0u) snd_d0_b(c, (uint8_t)((uint8_t)c->d0 + (sor2_r8(a6 + 0x70u) >> 3)));
    if ((c->d0 & 0x10u) != 0u) c->d0 = 0x0Fu;
    snd_d0_b(c, (uint8_t)((uint8_t)c->d0 | 0x10u | ((uint8_t)c->d7 & 0xF0u)));
    psg_out(c, (uint8_t)c->d0);
}

/*
 * @routine $042388: the envelope level +$1C scaled by the volume +$16 + 1
 * (less the release volume +$73 halved, when set and no note sounds) as
 * the attenuation; +$17 keeps the level.
 */
static void psg_envelope_out(snd_ch_t *c) {
    const uint32_t a6 = c->a6;
    const uint32_t level = sor2_r8(a6 + 0x1Cu);
    const uint16_t scale = (uint8_t)(sor2_r8(a6 + 0x16u) + 1u);
    const uint32_t product = level * scale; /* MULU; LSR.W #8 */
    c->d0 = (product & 0xFFFF0000u) | (uint16_t)((product & 0xFFFFu) >> 8);
    if ((sor2_r8(a6) & 0x04u) == 0u && (sor2_r8(a6 + 0x74u) & 0x20u) != 0u) {
        snd_d0_b(c, (uint8_t)((uint8_t)((uint8_t)c->d0 + sor2_r8(a6 + 0x73u)) >> 1));
    }
    snd_d0_b(c, (uint8_t)((uint8_t)c->d0 ^ 0x0Fu));
    sor2_w8(a6 + 0x15u, (uint8_t)c->d0);
    psg_volume(c);
    sor2_w8(a6 + 0x17u, sor2_r8(a6 + 0x1Cu));
}

/* @routine $042376: the release: the level down by +$8F to 0. */
static void psg_release(snd_ch_t *c) {
    const uint32_t a6 = c->a6;
    const uint8_t level = sor2_r8(a6 + 0x1Cu), step = sor2_r8(a6 + 0x8Fu);
    sor2_w8(a6 + 0x1Cu, level < step ? 0x00u : (uint8_t)(level - step));
    psg_envelope_out(c);
}

/*
 * @routine $0422F8: one envelope step by the phase in +$74: attack (bit 0,
 * up by +$8B to $FF), decay (bit 1, down by +$8C to the sustain +$8D),
 * sustain (bit 2, down by +$8E to 0), else the release.
 */
static void psg_envelope(snd_ch_t *c) {
    const uint32_t a6 = c->a6;
    const uint8_t phase = sor2_r8(a6 + 0x74u);
    const uint8_t level = sor2_r8(a6 + 0x1Cu);
    if ((phase & 0x01u) != 0u) {
        const unsigned sum = (unsigned)level + sor2_r8(a6 + 0x8Bu);
        const uint8_t v = sum > 0xFFu ? 0xFFu : (uint8_t)sum;
        sor2_w8(a6 + 0x1Cu, v);
        if (v == 0xFFu) sor2_w8(a6 + 0x74u, (uint8_t)(sor2_r8(a6 + 0x74u) ^ 0x03u));
    } else if ((phase & 0x02u) != 0u) {
        const uint8_t step = sor2_r8(a6 + 0x8Cu), sustain = sor2_r8(a6 + 0x8Du);
        uint8_t v = (uint8_t)(level - step);
        if (level < step || v < sustain) v = sustain;
        sor2_w8(a6 + 0x1Cu, v);
        if (v == sustain) sor2_w8(a6 + 0x74u, (uint8_t)(sor2_r8(a6 + 0x74u) ^ 0x06u));
    } else if ((phase & 0x04u) != 0u) {
        const uint8_t step = sor2_r8(a6 + 0x8Eu);
        const uint8_t v = level < step ? 0x00u : (uint8_t)(level - step);
        sor2_w8(a6 + 0x1Cu, v);
        if (v == 0u) sor2_w8(a6 + 0x74u, (uint8_t)(sor2_r8(a6 + 0x74u) & 0xF8u));
    } else {
        psg_release(c);
        return;
    }
    psg_envelope_out(c);
}

/* $04225E: the period (+$0A, the detune and the modulation shifted by the octave +$75), 1-$3FF, when it changed. */
static void psg_frequency(snd_ch_t *c) {
    const uint32_t a6 = c->a6;
    const uint16_t pitch = (uint16_t)(sor2_r16(a6 + 0x20u) + sor2_r16(a6 + 0x7Cu));
    const unsigned shift = sor2_r8(a6 + 0x75u) & 63u; /* ASR.W D1,D0 */
    int32_t v = (int16_t)pitch;
    v = shift >= 16u ? (v < 0 ? -1 : 0) : (v >> shift);
    uint16_t f = (uint16_t)((uint16_t)v + sor2_r16(a6 + 0x0Au));
    if ((int16_t)f < 1) f = 1u;
    else if ((int16_t)f > 0x3FF) f = 0x3FFu;
    c->d0 = (c->d0 & 0xFFFF0000u) | f;
    if (f == sor2_r16(a6 + 0x08u)) return;
    sor2_w16(a6 + 0x08u, f);
    if (sor2_r8(a6 + 0x1Au) != 0u || snd_masked(c)) return;
    snd_psg_write((uint8_t)((f & 0x0Fu) | snd_hdr(0x12u)));
    snd_psg_write((uint8_t)((f >> 4) & 0x3Fu));
}

/*
 * @routine $0425A0: a zero byte in the sequence. A sub-sequence's return
 * (+$22) continues there on a music channel unless bit 4 of the header's
 * +$0C. Otherwise the channel is turned off; an effect channel gives its
 * channel back: noise ($E0) to the music channel noted in the header's
 * +$13 (its noise control rewritten), a tone channel to the music channel
 * A6 - $500 (its period rewritten); the header's flag for it cleared.
 */
static void psg_sequence_end(snd_ch_t *c) {
    const uint32_t a6 = c->a6;
    const uint32_t back = sor2_r32(a6 + 0x22u);
    if (back != 0u && !snd_effect(c) && (snd_hdr(0x0Cu) & 0x10u) == 0u) {
        c->a0 = back;
        return;
    }
    (void)snd_bset(a6, 0x10u);
    if (!snd_effect(c)) return;
    if ((uint8_t)c->d7 != 0xE0u) {
        const uint32_t music = a6 - 0x500u;
        sor2_w16(music + 0x08u, 0x0000u);
        (void)snd_bclr(music + 0x01u, 0x40u);
        snd_d0_w(c, (uint16_t)(((uint16_t)c->d7 >> 5) - 5u));
        sor2_w8(SND_HDR + 0x0Fu + (uint32_t)(int32_t)(int16_t)(uint16_t)c->d0, 0x00u);
        return;
    }
    sor2_w8(a6 + 0x1Au, 0x00u);
    const uint8_t owner = snd_hdr(0x13u);
    if (owner == 0u) return;
    const uint32_t d1 = (uint32_t)(uint16_t)(owner - 1u) * 0xA0u;
    const uint32_t music = PSG_MUSIC + (uint32_t)(int32_t)(int16_t)(uint16_t)d1;
    (void)snd_bclr(music + 0x01u, 0x40u);
    snd_d0_b(c, sor2_r8(music + 0x1Au));
    if ((uint8_t)c->d0 != 0u) {
        snd_d0_b(c, (uint8_t)((uint8_t)c->d0 | sor2_r8(music + 0x1Bu) | 0x04u));
        psg_out(c, (uint8_t)c->d0);
    }
    sor2_w8(SND_HDR + 0x10u, 0x00u);
}

/* @routine $0424E4 ($F7): noise mode (operand: anything but 8) or back to a tone (8). */
static void cmd_noise(snd_ch_t *c) {
    const uint32_t a6 = c->a6;
    const uint8_t v = snd_rd8(c->a0);
    c->a0 += 1u;
    snd_d0_b(c, v);
    if (v == 8u) {
        /* $042542 */
        if (!snd_effect(c)) sor2_w8(SND_HDR + 0x13u, 0x00u);
        sor2_w8(a6 + 0x1Au, 0x00u);
        snd_d7_b(c, snd_hdr(0x12u));
        psg_out(c, (uint8_t)c->d7);
        return;
    }
    psg_out(c, (uint8_t)c->d7);
    if (!snd_effect(c)) {
        /* the music channel that has the noise: 1-3 */
        snd_d0_w(c, (uint16_t)(((uint16_t)c->d7 >> 5) - 3u));
        sor2_w8(SND_HDR + 0x13u, (uint8_t)c->d0);
    } else if (snd_hdr(0x13u) != 0u) {
        /* an effect takes the noise from the music channel that has it */
        c->d0 = (uint32_t)(uint16_t)(snd_hdr(0x13u) - 1u) * 0xA0u;
        (void)snd_bset(PSG_MUSIC + (uint32_t)(int32_t)(int16_t)(uint16_t)c->d0 + 0x01u, 0x40u);
    }
    snd_d0_b(c, 0xE0u);
    sor2_w8(a6 + 0x1Au, 0xE0u);
    snd_d7_b(c, 0xE0u);
    snd_d0_b(c, 0xE4u);
    psg_out(c, 0xE4u);
}

void snd_psg_cmd(snd_ch_t *c, uint32_t target) {
    const uint32_t a6 = c->a6;
    switch (target) {
    case 0x042408u: /* @routine $042408 ($F2): the detune +$20 set or added to; the period rewritten */
        sor2_w16(a6 + 0x08u, 0x0000u);
        snd_d0_w(c, (uint16_t)(snd_rd8(c->a0 + 1u) << 8 | snd_rd8(c->a0)));
        c->a0 += 2u;
        if (snd_rd8(c->a0++) == 0u) sor2_w16(a6 + 0x20u, (uint16_t)c->d0);
        else sor2_w16(a6 + 0x20u, (uint16_t)(sor2_r16(a6 + 0x20u) + (uint16_t)c->d0));
        break;
    case 0x042444u: /* @routine $042444 ($FA): the envelope +$8A-$8F from the sequence; envelope on */
        for (uint32_t i = 0u; i < 6u; i++) sor2_w8(a6 + 0x8Au + i, snd_rd8(c->a0 + i));
        c->a0 += 6u;
        (void)snd_bset(a6 + 0x01u, 0x10u);
        break;
    case 0x04245Cu: { /* @routine $04245C ($F0): the instrument: an envelope from the table; envelope on */
        c->d0 = snd_rd8(c->a0);
        c->a0 += 1u;
        sor2_w8(a6 + 0x14u, (uint8_t)c->d0);
        c->d0 *= 2u;
        uint32_t a1 = ENVELOPES + c->d0;
        c->d0 *= 2u;
        a1 += c->d0;
        for (uint32_t i = 0u; i < 6u; i++) sor2_w8(a6 + 0x8Au + i, sor2_data(a1 + i, 1u)[0]);
        (void)snd_bset(a6 + 0x01u, 0x10u);
        if (snd_bclr(a6 + 0x01u, 0x80u)) sor2_w16(a6 + 0x08u, (uint16_t)c->d0);
        break;
    }
    case 0x042494u: /* @routine $042494 ($F1): the volume (plus +$78 on an effect), 0 when negative */
        snd_d0_b(c, snd_rd8(c->a0));
        c->a0 += 1u;
        if (snd_effect(c)) snd_d0_b(c, (uint8_t)((uint8_t)c->d0 + sor2_r8(a6 + 0x78u)));
        if (((uint8_t)c->d0 & 0x80u) != 0u) c->d0 = 0u;
        sor2_w8(a6 + 0x16u, (uint8_t)c->d0);
        snd_d0_b(c, (uint8_t)((uint8_t)c->d0 ^ 0x0Fu));
        sor2_w8(a6 + 0x15u, (uint8_t)c->d0);
        break;
    case 0x0424B4u: { /* @routine $0424B4 ($FB): the volume changed by a signed byte, kept in 0-$F */
        c->d0 = snd_rd8(c->a0);
        c->a0 += 1u;
        const int8_t v = (int8_t)(uint8_t)(sor2_r8(a6 + 0x16u) + (uint8_t)c->d0);
        sor2_w8(a6 + 0x16u, (uint8_t)v);
        if (v > 0x0F) sor2_w8(a6 + 0x16u, 0x0Fu);
        else if (v < 0) sor2_w8(a6 + 0x16u, 0x00u);
        snd_d0_b(c, (uint8_t)(sor2_r8(a6 + 0x16u) ^ 0x0Fu));
        sor2_w8(a6 + 0x15u, (uint8_t)c->d0);
        break;
    }
    case 0x0424E4u:
        cmd_noise(c);
        break;
    case 0x042560u: { /* @routine $042560 ($F8): the noise rate from the operand ($0B and $16 the steps) */
        const uint8_t v = snd_rd8(c->a0);
        c->a0 += 1u;
        snd_d0_b(c, v);
        const uint8_t rate = v <= 0x0Bu ? 0u : (v <= 0x16u ? 1u : 2u);
        psg_out(c, (uint8_t)c->d7);
        sor2_w8(a6 + 0x1Bu, rate);
        snd_d0_b(c, (uint8_t)(sor2_r8(a6 + 0x1Au) | sor2_r8(a6 + 0x1Bu) | 0x04u));
        psg_out(c, (uint8_t)c->d0);
        snd_d7_b(c, sor2_r8(a6 + 0x1Au));
        break;
    }
    case 0x0425A0u:
        psg_sequence_end(c);
        break;
    default:
        sor2_outside_slice(target);
        break;
    }
}

/*
 * $042098: the sequence when the note has ended: commands and zero bytes
 * until a note or a rest. False when the channel was turned off (the
 * routine then returns, $0423E2).
 */
static bool psg_sequence(snd_ch_t *c) {
    const uint32_t a6 = c->a6;
    sor2_w8(a6, (uint8_t)(sor2_r8(a6) & 0xF2u));
    uint8_t d2;
    for (;;) {
        c->a0 = sor2_r32(a6 + 0x02u);
        d2 = snd_rd8(c->a0);
        c->a0 += 1u;
        if (d2 >= 0xF0u) {
            snd_command(c, PSG_COMMANDS, d2);
        } else if (d2 == 0u) {
            psg_sequence_end(c);
        } else {
            break;
        }
        /* $0423D2 */
        sor2_w32(a6 + 0x02u, c->a0);
        if ((sor2_r8(a6) & 0x10u) != 0u) return false;
    }
    if ((d2 & 0x80u) == 0u) {
        /* $0420CA: a note (octave in the high nibble), then its length */
        (void)snd_bclr(a6, 0x08u);
        (void)snd_bset(a6, 0x04u);
        uint16_t d3 = snd_rd8(c->a0);
        c->a0 += 1u;
        sor2_w8(a6 + 0x76u, sor2_r8(a6 + 0x77u));
        sor2_w8(a6 + 0x77u, (uint8_t)d3);
        if (d3 != sor2_r8(a6 + 0x76u) || (sor2_r8(a6) & 0x02u) == 0u) {
            snd_mod_reset(c);
            if ((sor2_r8(a6 + 0x01u) & 0x10u) != 0u) {
                /* the envelope restarts at its attack */
                sor2_w8(a6 + 0x74u, 0x01u);
                sor2_w8(a6 + 0x1Cu, sor2_r8(a6 + 0x8Au));
                psg_envelope_out(c);
            }
        }
        const uint16_t d4 = (uint16_t)(d3 >> 4);
        d3 = (uint16_t)((d3 & 0x0Fu) * 2u);
        uint16_t period = sor2_be16(sor2_data(PSG_FREQUENCIES + d3, 2u));
        period = (d4 & 63u) >= 16u ? 0u : (uint16_t)(period >> (d4 & 63u)); /* LSR.W D4,D0 */
        c->d0 = (c->d0 & 0xFFFF0000u) | period;
        sor2_w8(a6 + 0x75u, (uint8_t)d4);
        sor2_w16(a6 + 0x0Au, period);
        sor2_w8(a6 + 0x06u, d2);
        const uint8_t gate = sor2_r8(a6 + 0x18u);
        sor2_w8(a6 + 0x07u, d2 > gate ? (uint8_t)(d2 - gate) : sor2_r8(a6 + 0x06u));
    } else {
        /* $04214C: a rest */
        d2 &= 0x7Fu;
        if ((sor2_r8(a6) & 0x02u) == 0u) {
            const uint8_t f74 = sor2_r8(a6 + 0x74u);
            if ((f74 & 0x10u) != 0u || (f74 & 0x20u) == 0u) {
                psg_note_off(c);
                sor2_w16(a6 + 0x08u, 0xFFFFu);
            }
            (void)snd_bset(a6, 0x08u);
        }
        sor2_w8(a6 + 0x06u, d2);
        sor2_w8(a6 + 0x07u, d2);
    }
    /* $04217C */
    (void)snd_bclr(a6, 0x02u);
    if (snd_rd8(c->a0) == 0xFDu) {
        (void)snd_bset(a6, 0x02u);
        c->a0 += 1u;
    }
    sor2_w32(a6 + 0x02u, c->a0);
    return true;
}

/*
 * @routine $042030: one PSG channel for one frame. Unless it is off: the
 * gate counted down (at zero an untied note is released: the envelope's
 * release, the release volume, or silence), the note counted down and the
 * sequence read, the envelope or the volume, the modulation, (music) the
 * fade, then the period.
 */
void snd_psg_channel(snd_ch_t *c) {
    const uint32_t a6 = c->a6;
    sor2_w8(SND_HDR + 0x12u, (uint8_t)c->d7);
    if (sor2_r8(a6 + 0x1Au) != 0u) snd_d7_b(c, sor2_r8(a6 + 0x1Au));
    if ((sor2_r8(a6) & 0x10u) != 0u) return;
    if (snd_dec8(a6 + 0x07u) == 0u && (sor2_r8(a6) & 0x02u) == 0u) {
        (void)snd_bclr(a6, 0x04u);
        if ((sor2_r8(a6 + 0x01u) & 0x10u) != 0u) {
            sor2_w8(a6 + 0x74u, (uint8_t)(sor2_r8(a6 + 0x74u) & 0xF8u));
            psg_release(c);
        } else if ((sor2_r8(a6 + 0x74u) & 0x20u) != 0u) {
            snd_d0_b(c, (uint8_t)((uint8_t)(sor2_r8(a6 + 0x16u) - sor2_r8(a6 + 0x73u)) >> 1));
            snd_d0_b(c, (uint8_t)((uint8_t)c->d0 ^ 0x0Fu));
            sor2_w8(a6 + 0x15u, (uint8_t)c->d0);
            psg_volume(c);
        } else {
            sor2_w8(a6 + 0x1Cu, 0x00u);
            psg_note_off(c);
        }
    }
    if (snd_dec8(a6 + 0x06u) == 0u && !psg_sequence(c)) return;
    /* $042194 */
    if ((sor2_r8(a6 + 0x01u) & 0x10u) != 0u) {
        psg_envelope(c);
    } else if ((sor2_r8(a6) & 0x04u) != 0u) {
        snd_d0_b(c, (uint8_t)(sor2_r8(a6 + 0x16u) ^ 0x0Fu));
        sor2_w8(a6 + 0x15u, (uint8_t)c->d0);
        psg_volume(c);
    }
    snd_mod_step(c);
    if (!snd_effect(c) && snd_fade(c)) {
        sor2_w8(a6 + 0x71u, snd_hdr(0x0Au));
        if ((sor2_r8(a6) & 0x04u) == 0u) psg_volume(c);
    }
    psg_frequency(c);
}
