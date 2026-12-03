/*
 * $042030: one PSG channel of the sound driver for one frame (EXP-0049),
 * with A6 = the channel block, A3 = the PSG port and D7.B = the channel's
 * latch bits ($80, $A0, $C0; bit 31 set for a sound-effect channel).
 *
 * Unless the channel is off (bit 4 of +$00), it counts down the gate (+$07)
 * and the note (+$06). When the note ends it reads the sequence at +$02:
 * commands ($F0-$FF, through the table at $0423E8), a zero byte (the
 * sequence's end, $0425A0), a duration with bit 7 set (a rest), or a note
 * byte followed by its length. A note looks up its tone in the table at
 * $042956 (12 tones, shifted down by the octave), restarts the modulation
 * and, with bit 4 of +$01, the volume envelope. Every frame it then runs
 * the envelope ($0422F8) or the volume, the modulation ($040E08), the
 * music fade from the header flags (music channels only), and writes the
 * tone (two PSG bytes) when it changed. +$1A nonzero replaces D7.B (the
 * noise channel), and then no tone is written.
 *
 * Block fields (as used here): +$00 flags (bit 1 tie, 2 note on, 3 rest,
 * 4 off), +$01 flags (bit 3 fade, 4 envelope, 6 port masked by an effect),
 * +$02 sequence, +$06/$07 note length and gate count, +$08 tone written,
 * +$0A tone, +$15/$16 attenuation and volume, +$17/$1C envelope level,
 * +$18 gate, +$1A latch override, +$1B noise mode, +$20 detune, +$22
 * return address of a sub-sequence, +$70-$72 fade, +$73 volume offset,
 * +$74 envelope phase bits, +$75 octave shift, +$76/$77 last notes, +$78
 * effect volume, +$8A-$8F envelope parameters.
 *
 * Paths that never ran in any test (route and soak, EXP-0049) are run as
 * 68000 code: commands $F9, $FA, $FC, $FD, the never-ran sub-commands of
 * $F4 and $FF, and the never-ran cases of $F0, $F1, $F7, $F8, $FB are
 * called as 68000 code at the dispatch (snd_ch_call68k), decided before the
 * handler changes anything; the rest of the channel routine from $042076,
 * $04213E, $0421AA, $0421CE, $042364, $04236E, $0423AA, $0425DC and
 * $04260E goes to the 68000 code there (snd_ch_resume), with the stack
 * and the registers that code reads as the original has them.
 */
#include "../native.h"
#include "sor2_snd.h"

enum {
    TONES = 0x00042956u,       /* 12 words */
    ENVELOPES = 0x0004296Eu,   /* 6 bytes each */
    COMMANDS = 0x000423E8u,    /* the command table: word offsets from here */
    R_AFTER_RELEASE = 0x00042098u,
    R_AFTER_VOLUME = 0x00042112u,
    R_AFTER_ENVELOPE = 0x000421A0u,
    R_AFTER_END = 0x000420BEu,
};

/* $0422B4: silence the channel (attenuation $F) unless an effect has the port. */
static void psg_silence(snd_ch_t *c) {
    snd_t *s = c->s;
    s->cyc += 4u + 4u + 16u;
    if ((snd_r8(s, c->a6 + 0x01u) & 0x40u) != 0u) {
        s->cyc += 10u;
    } else {
        s->cyc += 8u;
        snd_psg_w8(s, c->a3, (uint8_t)(0x1Fu | (uint8_t)c->d7));
        s->cyc += 8u;
    }
    s->cyc += 16u;
}

/* $0422C4: write the attenuation +$15 (with the fade +$70 when bit 3 of +$01). */
static void psg_attenuation(snd_ch_t *c) {
    snd_t *s = c->s;
    const uint32_t a6 = c->a6;
    uint8_t v = snd_r8(s, a6 + 0x15u);
    s->cyc += 12u + 16u;
    if ((snd_r8(s, a6 + 0x01u) & 0x08u) != 0u) {
        v = (uint8_t)(v + (snd_r8(s, a6 + 0x70u) >> 3));
        s->cyc += 8u + 12u + 12u + 4u;
    } else {
        s->cyc += 10u;
    }
    s->cyc += 10u; /* BTST #4,D0 */
    if ((v & 0x10u) != 0u) {
        v = 0x0Fu;
        s->cyc += 8u + 4u;
    } else {
        s->cyc += 10u;
    }
    v = (uint8_t)(v | 0x10u | ((uint8_t)c->d7 & 0xF0u));
    s->cyc += 8u + 4u + 8u + 4u + 16u;
    if ((snd_r8(s, a6 + 0x01u) & 0x40u) != 0u) {
        s->cyc += 10u;
    } else {
        s->cyc += 8u;
        snd_psg_w8(s, c->a3, v);
        s->cyc += 8u;
    }
    s->cyc += 16u;
}

/*
 * $042388: attenuation from the envelope level +$1C and the volume +$16,
 * written; +$17 = +$1C. `sp`, `ret`: the original's A7 and return address
 * here, for the hand-over at $0423AA.
 */
static void psg_volume(snd_ch_t *c, uint32_t sp, uint32_t ret) {
    snd_t *s = c->s;
    const uint32_t a6 = c->a6;
    const uint16_t level = snd_r8(s, a6 + 0x1Cu);
    const uint16_t volume = (uint8_t)(snd_r8(s, a6 + 0x16u) + 1u);
    const uint32_t product = (uint32_t)level * volume;
    uint32_t d0 = (product & 0xFFFF0000u) | ((product & 0xFFFFu) >> 8);
    s->cyc += 4u + 12u + 4u + 12u + 4u + 38u + 22u + 16u;
    for (uint16_t v = volume; v != 0u; v &= (uint16_t)(v - 1u)) s->cyc += 2u; /* MULU */
    if ((snd_r8(s, a6) & 0x04u) != 0u) {
        s->cyc += 10u;
    } else {
        s->cyc += 8u + 16u;
        if ((snd_r8(s, a6 + 0x74u) & 0x20u) != 0u) {
            s->cyc += 8u;
            s->cpu->d[0] = d0;
            snd_ch_resume(c, 0x0423AAu, sp, ret); /* the volume offset: never ran */
            return;
        }
        s->cyc += 10u;
    }
    if (SND_FORCE) {
        s->cpu->d[0] = d0;
        snd_ch_resume(c, 0x0423B0u, sp, ret);
        return;
    }
    snd_w8(s, a6 + 0x15u, (uint8_t)((uint8_t)d0 ^ 0x0Fu));
    s->cyc += 8u + 12u + 18u;
    psg_attenuation(c);
    snd_w8(s, a6 + 0x17u, snd_r8(s, a6 + 0x1Cu));
    s->cyc += 20u + 16u;
}

/* $042376: the release: level down by +$8F to zero, then the volume. */
static void psg_release(snd_ch_t *c, uint32_t sp, uint32_t ret) {
    snd_t *s = c->s;
    const uint32_t a6 = c->a6;
    const uint8_t level = snd_r8(s, a6 + 0x1Cu);
    const uint8_t rate = snd_r8(s, a6 + 0x8Fu);
    uint8_t v;
    s->cyc += 12u + 12u + 4u;
    if (level < rate) {
        v = 0u;
        s->cyc += 8u + 4u;
    } else {
        v = (uint8_t)(level - rate);
        s->cyc += 10u;
    }
    snd_w8(s, a6 + 0x1Cu, v);
    s->cyc += 12u;
    psg_volume(c, sp, ret);
}

/*
 * $0422F8: the envelope by the phase bits of +$74: attack (bit 0) up by
 * +$8B to $FF, decay (bit 1) down by +$8C to the sustain +$8D, sustain
 * (bit 2) down by +$8E, else the release; then the volume.
 */
static void psg_envelope(snd_ch_t *c, uint32_t sp, uint32_t ret) {
    snd_t *s = c->s;
    const uint32_t a6 = c->a6;
    const uint8_t phase = snd_r8(s, a6 + 0x74u);
    const uint8_t level = snd_r8(s, a6 + 0x1Cu);
    s->cyc += 16u;
    if ((phase & 0x01u) != 0u) {
        const unsigned sum = (unsigned)level + snd_r8(s, a6 + 0x8Bu);
        const uint8_t v = sum > 0xFFu ? 0xFFu : (uint8_t)sum;
        s->cyc += 8u + 12u + 12u + 4u + (sum > 0xFFu ? 8u + 8u : 10u);
        snd_w8(s, a6 + 0x1Cu, v);
        s->cyc += 12u + 8u;
        if (v != 0xFFu) {
            s->cyc += 10u;
        } else {
            snd_w8(s, a6 + 0x74u, (uint8_t)(snd_r8(s, a6 + 0x74u) ^ 0x03u));
            s->cyc += 8u + 20u + 10u;
        }
        psg_volume(c, sp, ret);
        return;
    }
    s->cyc += 10u + 16u;
    if ((phase & 0x02u) != 0u) {
        const uint8_t rate = snd_r8(s, a6 + 0x8Cu);
        const uint8_t sustain = snd_r8(s, a6 + 0x8Du);
        uint8_t v;
        s->cyc += 8u + 12u + 12u + 12u + 4u;
        if (level < rate) {
            v = sustain;
            s->cyc += 10u + 4u;
        } else {
            v = (uint8_t)(level - rate);
            s->cyc += 8u + 4u;
            if (v >= sustain) {
                s->cyc += 10u;
            } else {
                v = sustain;
                s->cyc += 8u + 4u;
            }
        }
        snd_w8(s, a6 + 0x1Cu, v);
        s->cyc += 12u + 4u;
        if (v != sustain) {
            s->cyc += 10u;
        } else {
            snd_w8(s, a6 + 0x74u, (uint8_t)(snd_r8(s, a6 + 0x74u) ^ 0x06u));
            s->cyc += 8u + 20u + 10u;
        }
        psg_volume(c, sp, ret);
        return;
    }
    s->cyc += 10u + 16u;
    if ((phase & 0x04u) != 0u) {
        const uint8_t rate = snd_r8(s, a6 + 0x8Eu);
        s->cyc += 8u + 12u + 12u + 4u;
        if (level < rate) {
            s->cyc += 8u;
            snd_ch_resume(c, 0x042364u, sp, ret); /* clamp to 0: never ran */
            return;
        }
        const uint8_t v = (uint8_t)(level - rate);
        s->cyc += 10u + 12u + 4u;
        snd_w8(s, a6 + 0x1Cu, v);
        if (v == 0u) {
            s->cyc += 8u;
            snd_ch_resume(c, 0x04236Eu, sp, ret); /* sustain ended: never ran */
            return;
        }
        s->cyc += 10u;
        psg_volume(c, sp, ret);
        return;
    }
    s->cyc += 10u;
    psg_release(c, sp, ret);
}

/*
 * $0425A0: the zero byte. With a sub-sequence return (+$22) on a music
 * channel while the header's bit 4 of +$0C is clear, A0 = +$22. Otherwise
 * the channel is turned off; for an effect channel on the noise latch with
 * no other effect waiting (header +$13 zero), +$1A is cleared too. Other
 * effect cases never ran and go to the 68000 code.
 */
static void psg_sequence_end(snd_ch_t *c, uint32_t sp) {
    snd_t *s = c->s;
    const uint32_t a6 = c->a6;
    const bool effect = (c->d7 & 0x80000000u) != 0u;
    s->cyc += 16u;
    if (snd_r32(s, a6 + 0x22u) != 0u) {
        s->cyc += 8u + 10u;
        if (!effect) {
            s->cyc += 8u + 16u;
            if ((snd_r8(s, SND_BASE + 0x0Cu) & 0x10u) == 0u) {
                c->a0 = snd_r32(s, a6 + 0x22u);
                s->cyc += 8u + 16u + 16u;
                return;
            }
        }
        s->cyc += 10u;
    } else {
        s->cyc += 10u;
    }
    snd_w8(s, a6, (uint8_t)(snd_r8(s, a6) | 0x10u));
    s->cyc += 20u + 10u;
    if (!effect) {
        s->cyc += 10u + 16u;
        return;
    }
    s->cyc += 8u + 12u + 8u;
    if ((uint8_t)c->d7 != 0xE0u) {
        s->cyc += 10u;
        snd_ch_resume(c, 0x04260Eu, sp, R_AFTER_END); /* never ran */
        return;
    }
    snd_w8(s, a6 + 0x1Au, 0x00u);
    const uint8_t waiting = snd_r8(s, SND_BASE + 0x13u);
    s->cyc += 8u + 16u + 4u + 12u;
    if (waiting != 0u) {
        s->cyc += 8u;
        s->cpu->d[1] = waiting;
        snd_ch_resume(c, 0x0425DCu, sp, R_AFTER_END); /* never ran */
        return;
    }
    s->cyc += 10u + 16u;
}

/* $04245C ($F0): the envelope parameters +$8A-$8F from the table, envelope on. */
static bool cmd_envelope_peek(const snd_ch_t *c) {
    return (snd_r8(c->s, c->a6 + 0x01u) & 0x80u) != 0u; /* MOVE.W D0,8(A6): never ran */
}
static void cmd_envelope(snd_ch_t *c) {
    snd_t *s = c->s;
    const uint32_t a6 = c->a6;
    const uint8_t n = nat_r8(s->cpu, c->a0);
    c->a0 += 1u;
    snd_w8(s, a6 + 0x14u, n);
    const uint32_t from = ENVELOPES + 6u * n;
    for (uint32_t i = 0u; i < 6u; i++) snd_w8(s, a6 + 0x8Au + i, nat_r8(s->cpu, from + i));
    snd_w8(s, a6 + 0x01u, (uint8_t)((snd_r8(s, a6 + 0x01u) | 0x10u) & ~0x80u));
    s->cyc += 4u + 8u + 12u + 8u + 8u + 4u + 8u + 4u + 8u + 6u * 12u + 20u + 20u + 10u + 16u;
}

/* $042494 ($F1): the volume +$16 (plus +$78 on effect channels), attenuation +$15. */
static bool cmd_volume_peek(const snd_ch_t *c) {
    uint8_t v = nat_r8(c->s->cpu, c->a0);
    if ((c->d7 & 0x80000000u) != 0u) v = (uint8_t)(v + snd_r8(c->s, c->a6 + 0x78u));
    return (v & 0x80u) != 0u; /* clamp to 0: never ran */
}
static void cmd_volume(snd_ch_t *c) {
    snd_t *s = c->s;
    uint8_t v = nat_r8(s->cpu, c->a0);
    c->a0 += 1u;
    s->cyc += 8u + 10u;
    if ((c->d7 & 0x80000000u) != 0u) {
        v = (uint8_t)(v + snd_r8(s, c->a6 + 0x78u));
        s->cyc += 8u + 12u;
    } else {
        s->cyc += 10u;
    }
    snd_w8(s, c->a6 + 0x16u, v);
    snd_w8(s, c->a6 + 0x15u, (uint8_t)(v ^ 0x0Fu));
    s->cyc += 4u + 10u + 12u + 8u + 12u + 16u;
}

/* $042408 ($F2): the detune +$20 set (or, with a nonzero third byte, added); +$08 = 0. */
static void cmd_detune(snd_ch_t *c) {
    snd_t *s = c->s;
    const uint16_t v = (uint16_t)(nat_r8(s->cpu, c->a0) | (nat_r8(s->cpu, c->a0 + 1u) << 8));
    const uint8_t add = nat_r8(s->cpu, c->a0 + 2u);
    c->a0 += 3u;
    snd_w16(s, c->a6 + 0x08u, 0u);
    s->cyc += 16u + 12u + 22u + 8u + 8u + 8u;
    if (add != 0u) {
        snd_w16(s, c->a6 + 0x20u, (uint16_t)(snd_r16(s, c->a6 + 0x20u) + v));
        s->cyc += 10u + 16u + 16u;
    } else {
        snd_w16(s, c->a6 + 0x20u, v);
        s->cyc += 8u + 12u + 16u;
    }
}

/*
 * $0424E4 ($F7): the noise channel. Operand 8: release it (effect: header
 * +$13 cleared too), +$1A cleared, D7.B = header +$12, written to the
 * port. Otherwise, on an effect channel with no effect waiting: the
 * channel's latch written, then D7.B = +$1A = $E0 and $E4 written.
 */
static bool cmd_noise_peek(const snd_ch_t *c) {
    if (nat_r8(c->s->cpu, c->a0) == 0x08u) return false;
    return (c->d7 & 0x80000000u) == 0u || snd_r8(c->s, SND_BASE + 0x13u) != 0u;
}
static void cmd_noise(snd_ch_t *c) {
    snd_t *s = c->s;
    const uint32_t a6 = c->a6;
    const uint8_t op = nat_r8(s->cpu, c->a0);
    c->a0 += 1u;
    const bool masked = (snd_r8(s, a6 + 0x01u) & 0x40u) != 0u;
    s->cyc += 8u + 8u;
    if (op == 0x08u) {
        s->cyc += 10u + 10u;
        if ((c->d7 & 0x80000000u) != 0u) {
            s->cyc += 10u;
        } else {
            snd_w8(s, SND_BASE + 0x13u, 0x00u);
            s->cyc += 8u + 16u;
        }
        snd_w8(s, a6 + 0x1Au, 0x00u);
        c->d7 = nat_with_b(c->d7, snd_r8(s, SND_BASE + 0x12u));
        s->cyc += 16u + 12u + 16u;
        if (masked) {
            s->cyc += 10u;
        } else {
            s->cyc += 8u;
            snd_psg_w8(s, c->a3, (uint8_t)c->d7);
            s->cyc += 8u;
        }
        s->cyc += 16u;
        return;
    }
    s->cyc += 8u + 16u;
    if (masked) {
        s->cyc += 10u;
    } else {
        s->cyc += 8u;
        snd_psg_w8(s, c->a3, (uint8_t)c->d7);
        s->cyc += 8u;
    }
    s->cyc += 10u + 10u + 12u + 10u; /* BTST #31, BNE, TST.B $13(A5), BEQ */
    snd_w8(s, a6 + 0x1Au, 0xE0u);
    c->d7 = nat_with_b(c->d7, 0xE0u);
    s->cyc += 8u + 12u + 4u + 8u + 16u;
    if (masked) {
        s->cyc += 10u;
    } else {
        s->cyc += 8u;
        snd_psg_w8(s, c->a3, 0xE4u);
        s->cyc += 8u;
    }
    s->cyc += 16u;
}

/* $042560 ($F8): the noise mode +$1B (0 up to $0B, 1 up to $16), written. */
static bool cmd_noise_mode_peek(const snd_ch_t *c) {
    return nat_r8(c->s->cpu, c->a0) > 0x16u; /* mode 2: never ran */
}
static void cmd_noise_mode(snd_ch_t *c) {
    snd_t *s = c->s;
    const uint32_t a6 = c->a6;
    const uint8_t op = nat_r8(s->cpu, c->a0);
    c->a0 += 1u;
    uint8_t mode;
    s->cyc += 8u + 4u + 8u;
    if (op <= 0x0Bu) {
        mode = 0u;
        s->cyc += 10u;
    } else {
        mode = 1u;
        s->cyc += 8u + 8u + 8u + 4u + 10u;
    }
    const bool masked = (snd_r8(s, a6 + 0x01u) & 0x40u) != 0u;
    s->cyc += 16u;
    if (masked) {
        s->cyc += 10u;
    } else {
        s->cyc += 8u;
        snd_psg_w8(s, c->a3, (uint8_t)c->d7);
        s->cyc += 8u;
    }
    snd_w8(s, a6 + 0x1Bu, mode);
    const uint8_t out = (uint8_t)(snd_r8(s, a6 + 0x1Au) | mode | 0x04u);
    s->cyc += 12u + 12u + 12u + 8u + 16u;
    if (masked) {
        s->cyc += 10u;
    } else {
        s->cyc += 8u;
        snd_psg_w8(s, c->a3, out);
        s->cyc += 8u;
    }
    c->d7 = nat_with_b(c->d7, snd_r8(s, a6 + 0x1Au));
    s->cyc += 12u + 16u;
}

/* $0424B4 ($FB): the volume +$16 changed by a signed byte, attenuation +$15. */
static bool cmd_volume_add_peek(const snd_ch_t *c) {
    const int8_t v = (int8_t)(snd_r8(c->s, c->a6 + 0x16u) + nat_r8(c->s->cpu, c->a0));
    return v > 0x0F || v < 0; /* clamps: never ran */
}
static void cmd_volume_add(snd_ch_t *c) {
    snd_t *s = c->s;
    const uint8_t v = (uint8_t)(snd_r8(s, c->a6 + 0x16u) + nat_r8(s->cpu, c->a0));
    c->a0 += 1u;
    snd_w8(s, c->a6 + 0x16u, v);
    snd_w8(s, c->a6 + 0x15u, (uint8_t)(v ^ 0x0Fu));
    s->cyc += 4u + 8u + 16u + 16u + 10u + 12u + 10u + 12u + 8u + 12u + 16u;
}

/*
 * A command byte ($F0-$FF) at $0423C4: the JSR through the table, natively
 * when the handler and its case ran in a test, else as 68000 code.
 * `sp` is the channel routine's A7 (the JSR pushes below it).
 */
static void psg_command(snd_ch_t *c, uint8_t op) {
    snd_t *s = c->s;
    const uint32_t index = op - 0xF0u;
    const uint16_t word = nat_r16(s->cpu, COMMANDS + 2u * index);
    s->cyc += 8u + 4u + 14u + 22u; /* SUBI.B, ADD.W, MOVE.W (PC,D2.W), JSR (PC,D2.W) */
    bool native;
    switch (op) {
    case 0xF0u: native = !cmd_envelope_peek(c); break;
    case 0xF1u: native = !cmd_volume_peek(c); break;
    case 0xF2u: case 0xF3u: case 0xF5u: case 0xF6u: case 0xFEu: native = true; break;
    case 0xF4u: native = !snd_cmd_modulation_peek(c); break;
    case 0xF7u: native = !cmd_noise_peek(c); break;
    case 0xF8u: native = !cmd_noise_mode_peek(c); break;
    case 0xFBu: native = !cmd_volume_add_peek(c); break;
    case 0xFFu: native = !snd_cmd_extended_peek(c); break;
    default: native = false; break; /* $F9, $FA, $FC, $FD: never ran */
    }
    if (!native || SND_FORCE) {
        snd_ch_call68k(c, COMMANDS + (uint32_t)(int32_t)(int16_t)word, c->sp, word);
        return;
    }
    switch (op) {
    case 0xF0u: cmd_envelope(c); break;
    case 0xF1u: cmd_volume(c); break;
    case 0xF2u: cmd_detune(c); break;
    case 0xF3u: snd_cmd_set_gate(c); break;
    case 0xF4u: snd_cmd_modulation(c); break;
    case 0xF5u: snd_cmd_loop_start(c); break;
    case 0xF6u: snd_cmd_loop_end(c, c->sp - 4u); break;
    case 0xF7u: cmd_noise(c); break;
    case 0xF8u: cmd_noise_mode(c); break;
    case 0xFBu: cmd_volume_add(c); break;
    case 0xFEu: snd_cmd_loop_exit(c); break;
    default: snd_cmd_extended(c); break; /* $FF */
    }
}

/* The sequence when the note has ended ($0420A6 to $042190). Returns false when the routine has returned. */
static bool psg_read_sequence(snd_ch_t *c) {
    snd_t *s = c->s;
    const uint32_t a6 = c->a6;
    for (;;) {
        c->a0 = snd_r32(s, a6 + 0x02u);
        const uint8_t op = nat_r8(s->cpu, c->a0);
        c->a0 += 1u;
        s->cyc += 16u + 4u + 8u + 8u;
        if (op >= 0xF0u) {
            s->cyc += 10u;
            psg_command(c, op);
        } else if (op == 0u) {
            s->cyc += 12u + 4u + 8u + 18u;
            psg_sequence_end(c, c->sp - 4u);
            if (c->gone) return false;
            s->cyc += 10u;
        } else {
            break;
        }
        if (c->gone || s->cpu->faulted) return false;
        /* $0423D2: the channel turned off returns, else read on */
        s->cyc += 16u;
        if ((snd_r8(s, a6) & 0x10u) != 0u) {
            snd_w32(s, a6 + 0x02u, c->a0);
            s->cyc += 10u + 16u + 16u;
            return false;
        }
        snd_w32(s, a6 + 0x02u, c->a0);
        s->cyc += 8u + 16u + 10u;
    }
    const uint8_t op = nat_r8(s->cpu, c->a0 - 1u);
    uint8_t length = (uint8_t)(op & 0x7Fu);
    s->cyc += 12u + 4u + 10u + 12u; /* BCC.W, TST.B, BNE, BCLR #7,D2 */
    if ((op & 0x80u) != 0u) {
        /* $04214C: a rest */
        s->cyc += 10u + 16u;
        if ((snd_r8(s, a6) & 0x02u) != 0u) {
            s->cyc += 10u;
        } else {
            const uint8_t phase = snd_r8(s, a6 + 0x74u);
            bool silence;
            s->cyc += 8u + 16u;
            if ((phase & 0x10u) != 0u) {
                silence = true;
                s->cyc += 10u;
            } else {
                s->cyc += 8u + 16u;
                silence = (phase & 0x20u) == 0u;
                s->cyc += silence ? 8u : 10u;
            }
            if (silence) {
                s->cyc += 18u;
                psg_silence(c);
                snd_w16(s, a6 + 0x08u, 0xFFFFu);
                s->cyc += 16u;
            }
            snd_w8(s, a6, (uint8_t)(snd_r8(s, a6) | 0x08u));
            s->cyc += 20u;
        }
        snd_w8(s, a6 + 0x06u, length);
        snd_w8(s, a6 + 0x07u, length);
        s->cyc += 12u + 12u;
    } else {
        /* $0420CA: a note */
        const uint8_t note = nat_r8(s->cpu, c->a0);
        c->a0 += 1u;
        snd_w8(s, a6, (uint8_t)((snd_r8(s, a6) & ~0x08u) | 0x04u));
        const uint8_t last = snd_r8(s, a6 + 0x77u);
        snd_w8(s, a6 + 0x76u, last);
        snd_w8(s, a6 + 0x77u, note);
        s->cyc += 12u + 20u + 20u + 4u + 8u + 20u + 12u + 12u;
        bool restart;
        if (note != last) {
            restart = true;
            s->cyc += 10u;
        } else {
            s->cyc += 8u + 16u;
            restart = (snd_r8(s, a6) & 0x02u) == 0u;
            s->cyc += restart ? 8u : 10u;
        }
        if (restart) {
            s->cyc += 18u;
            snd_mod_reset(c);
            s->cyc += 16u;
            if ((snd_r8(s, a6 + 0x01u) & 0x10u) == 0u) {
                s->cyc += 10u;
            } else {
                snd_w8(s, a6 + 0x74u, 0x01u);
                snd_w8(s, a6 + 0x1Cu, snd_r8(s, a6 + 0x8Au));
                snd_w32(s, c->sp - 8u, length); /* MOVEM.L D2-D3,-(A7) */
                snd_w32(s, c->sp - 4u, note);
                s->cyc += 8u + 16u + 20u + 24u + 18u;
                psg_volume(c, c->sp - 12u, R_AFTER_VOLUME);
                if (c->gone) return false;
                s->cyc += 28u;
            }
        }
        const uint32_t octave = note >> 4;
        uint16_t tone = nat_r16(s->cpu, TONES + 2u * (note & 0x0Fu));
        tone = octave < 16u ? (uint16_t)(tone >> octave) : 0u;
        snd_w8(s, a6 + 0x75u, (uint8_t)octave);
        snd_w16(s, a6 + 0x0Au, tone);
        snd_w8(s, a6 + 0x06u, length);
        const uint8_t gate = snd_r8(s, a6 + 0x18u);
        s->cyc += 4u + 8u + 8u + 4u + 14u + 14u + 6u + 2u * octave + 12u + 12u + 12u + 12u + 4u;
        if (length <= gate) {
            s->cyc += 8u;
            s->cpu->d[2] = length;
            s->cpu->d[6] = gate;
            snd_ch_resume(c, 0x04213Eu, c->sp, 0u); /* gate not below the length: never ran */
            return false;
        }
        snd_w8(s, a6 + 0x07u, (uint8_t)(length - gate));
        s->cyc += 10u + 4u + 12u + 10u;
    }
    /* $04217C: a tie ($FD) after the note */
    snd_w8(s, a6, (uint8_t)(snd_r8(s, a6) & ~0x02u));
    s->cyc += 20u + 12u;
    if (nat_r8(s->cpu, c->a0) == 0xFDu) {
        snd_w8(s, a6, (uint8_t)(snd_r8(s, a6) | 0x02u));
        c->a0 += 1u;
        s->cyc += 8u + 20u + 8u;
    } else {
        s->cyc += 10u;
    }
    snd_w32(s, a6 + 0x02u, c->a0);
    s->cyc += 16u;
    return true;
}

/* The fade of the music channels from the header (+$0C bits 1-3, +$08-$0A), $0421C6 on. */
static bool psg_fade(snd_ch_t *c) {
    snd_t *s = c->s;
    const uint32_t a6 = c->a6;
    const uint8_t flags = snd_r8(s, SND_BASE + 0x0Cu);
    s->cyc += 16u; /* BTST #2,$C(A5) */
    if ((flags & 0x04u) != 0u) {
        s->cyc += 8u;
        snd_ch_resume(c, 0x0421CEu, c->sp, 0u); /* fade in: never ran */
        return false;
    }
    s->cyc += 10u + 16u;
    if ((flags & 0x02u) == 0u) {
        s->cyc += 10u;
        return true;
    }
    const uint8_t f1 = snd_r8(s, a6 + 0x01u);
    snd_w8(s, a6 + 0x01u, (uint8_t)(f1 | 0x08u));
    s->cyc += 8u + 20u;
    if ((f1 & 0x08u) != 0u) {
        s->cyc += 10u;
    } else {
        snd_w8(s, a6 + 0x70u, 0x00u);
        snd_w8(s, a6 + 0x72u, snd_r8(s, SND_BASE + 0x08u));
        snd_w8(s, a6 + 0x71u, snd_r8(s, SND_BASE + 0x0Au));
        s->cyc += 8u + 16u + 20u + 20u;
    }
    const uint8_t wait = (uint8_t)(snd_r8(s, a6 + 0x71u) - 1u);
    snd_w8(s, a6 + 0x71u, wait);
    s->cyc += 16u;
    if (wait != 0u) {
        s->cyc += 10u;
        return true;
    }
    const uint8_t v = (uint8_t)(snd_r8(s, a6 + 0x70u) + snd_r8(s, a6 + 0x72u));
    snd_w8(s, a6 + 0x70u, v);
    const uint8_t limit = snd_r8(s, SND_BASE + 0x09u);
    s->cyc += 8u + 12u + 16u + 12u + 12u;
    bool reload = true;
    if (v < limit) {
        s->cyc += 10u;
    } else {
        snd_w8(s, a6 + 0x70u, limit);
        s->cyc += 8u + 20u + 16u;
        if ((snd_r8(s, SND_BASE + 0x0Cu) & 0x08u) != 0u) {
            s->cyc += 10u;
        } else {
            /* faded out: the channel off, the driver paused */
            snd_w32(s, a6 + 0x22u, 0u);
            snd_w8(s, a6, (uint8_t)(snd_r8(s, a6) | 0x10u));
            snd_w8(s, SND_BASE + 0x0Cu, (uint8_t)(snd_r8(s, SND_BASE + 0x0Cu) | 0x01u));
            s->cyc += 8u + 24u + 20u + 20u + 10u;
            reload = false;
        }
    }
    if (reload) {
        snd_w8(s, a6 + 0x71u, snd_r8(s, SND_BASE + 0x0Au));
        s->cyc += 20u + 16u;
        if ((snd_r8(s, a6) & 0x04u) != 0u) {
            s->cyc += 10u;
        } else {
            s->cyc += 8u + 18u;
            psg_attenuation(c);
        }
    }
    return true;
}

/* $042030 */
void snd_psg_channel(snd_t *s, uint32_t block, uint32_t d7) {
    snd_ch_t ch = { .s = s, .a6 = block, .a0 = 0u, .d7 = d7, .a3 = SND_PSG, .a4 = s->cpu->a[4],
                    .sp = s->sp - 4u, .gone = false };
    snd_ch_t *c = &ch;
    const uint32_t a6 = block;
    c->a0 = s->cpu->a[0];
    snd_w8(s, SND_BASE + 0x12u, (uint8_t)d7);
    const uint8_t latch = snd_r8(s, a6 + 0x1Au);
    s->cyc += 12u + 12u;
    if (latch == 0u) {
        s->cyc += 10u;
    } else {
        c->d7 = nat_with_b(c->d7, latch);
        s->cyc += 8u + 12u;
    }
    s->cyc += 16u;
    if ((snd_r8(s, a6) & 0x10u) != 0u) {
        s->cyc += 8u + 16u;
        return;
    }
    const uint8_t gate = (uint8_t)(snd_r8(s, a6 + 0x07u) - 1u);
    snd_w8(s, a6 + 0x07u, gate);
    s->cyc += 10u + 16u;
    if (gate != 0u) {
        s->cyc += 10u;
    } else {
        /* the gate ran out: the note is released unless tied */
        s->cyc += 8u + 16u;
        if ((snd_r8(s, a6) & 0x02u) != 0u) {
            s->cyc += 10u;
        } else {
            snd_w8(s, a6, (uint8_t)(snd_r8(s, a6) & ~0x04u));
            s->cyc += 8u + 20u + 16u;
            if ((snd_r8(s, a6 + 0x01u) & 0x10u) != 0u) {
                snd_w8(s, a6 + 0x74u, (uint8_t)(snd_r8(s, a6 + 0x74u) & 0xF8u));
                s->cyc += 10u + 20u + 18u;
                psg_release(c, c->sp - 4u, R_AFTER_RELEASE);
                if (c->gone) return;
            } else {
                s->cyc += 8u + 16u;
                if ((snd_r8(s, a6 + 0x74u) & 0x20u) != 0u) {
                    s->cyc += 10u;
                    snd_ch_resume(c, 0x042076u, c->sp, 0u); /* never ran */
                    return;
                }
                snd_w8(s, a6 + 0x1Cu, 0x00u);
                s->cyc += 8u + 16u + 18u;
                psg_silence(c);
                s->cyc += 10u;
            }
        }
    }
    if (SND_FORCE) {
        snd_ch_resume(c, 0x042098u, c->sp, 0u);
        return;
    }
    /* $042098: the note length */
    const uint8_t left = (uint8_t)(snd_r8(s, a6 + 0x06u) - 1u);
    snd_w8(s, a6 + 0x06u, left);
    s->cyc += 16u;
    if (left != 0u) {
        s->cyc += 10u;
    } else {
        snd_w8(s, a6, (uint8_t)(snd_r8(s, a6) & 0xF2u));
        s->cyc += 12u + 20u;
        if (!psg_read_sequence(c)) return;
    }
    /* $042194: envelope or attenuation, modulation, fade */
    s->cyc += 16u;
    if ((snd_r8(s, a6 + 0x01u) & 0x10u) != 0u) {
        s->cyc += 8u + 18u;
        psg_envelope(c, c->sp - 4u, R_AFTER_ENVELOPE);
        if (c->gone) return;
        s->cyc += 10u;
    } else {
        s->cyc += 10u + 16u;
        if ((snd_r8(s, a6) & 0x04u) != 0u) {
            s->cyc += 8u;
            snd_ch_resume(c, 0x0421AAu, c->sp, 0u); /* never ran */
            return;
        }
        s->cyc += 10u;
    }
    s->cyc += 18u;
    snd_mod_step(c);
    s->cyc += 10u; /* BTST #31,D7 */
    if ((c->d7 & 0x80000000u) != 0u) {
        s->cyc += 10u;
    } else {
        s->cyc += 12u;
        if (!psg_fade(c)) return;
    }
    /* $04225E: the tone, written when it changed */
    uint16_t tone = (uint16_t)(snd_r16(s, a6 + 0x20u) + snd_r16(s, a6 + 0x7Cu));
    const unsigned shift = snd_r8(s, a6 + 0x75u) & 63u;
    tone = (uint16_t)((int16_t)tone >> (shift < 16u ? shift : 15u));
    tone = (uint16_t)(tone + snd_r16(s, a6 + 0x0Au));
    s->cyc += 12u + 12u + 4u + 12u + 6u + 2u * shift + 12u + 8u;
    if ((int16_t)tone < 1) {
        tone = 1u;
        s->cyc += 8u + 4u + 10u;
    } else {
        s->cyc += 10u + 8u;
        if ((int16_t)tone > 0x3FF) {
            tone = 0x3FFu;
            s->cyc += 8u + 8u;
        } else {
            s->cyc += 10u;
        }
    }
    s->cyc += 12u;
    if (tone == snd_r16(s, a6 + 0x08u)) {
        s->cyc += 10u + 16u;
        return;
    }
    snd_w16(s, a6 + 0x08u, tone);
    s->cyc += 8u + 12u + 12u;
    if (snd_r8(s, a6 + 0x1Au) != 0u) {
        s->cyc += 10u + 16u;
        return;
    }
    s->cyc += 8u + 16u;
    if ((snd_r8(s, a6 + 0x01u) & 0x40u) != 0u) {
        s->cyc += 10u + 16u;
        return;
    }
    s->cyc += 8u + 4u + 8u + 12u;
    snd_psg_w8(s, c->a3, (uint8_t)((tone & 0x0Fu) | snd_r8(s, SND_BASE + 0x12u)));
    s->cyc += 8u + 14u + 8u;
    snd_psg_w8(s, c->a3, (uint8_t)((tone >> 4) & 0x3Fu));
    s->cyc += 8u + 16u;
}
