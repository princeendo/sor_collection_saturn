/*
 * $040E46: one FM channel of the sound driver for one frame (EXP-0049,
 * stage D), with A6 = the channel block, A3 = the YM2612 part's port
 * ($A04000 for channels 1-3, $A04002 for 4-6), A4 = part 1 ($A04000, whose
 * status every write waits on) and D7 = the channel (0-2, 4-5; bit 31 set
 * for a sound-effect channel). Bit 2 of D7 selects part 2: D7.W - 4 is then
 * the channel within the part.
 *
 * Unless the channel is off (bit 4 of +$00) it counts down the gate (+$07):
 * when it runs out and the note is not tied, the note is released (a key
 * off, or with bit 5 of +$74 the carrier levels from the release volume).
 * It counts down the note (+$06); when the note ends it reads the
 * sequence: commands ($F0-$FF, through the table at $041B74), a zero byte
 * (the sequence's end, $041CA4), a rest (bit 7) or a note with its length.
 * A note sets the frequency (+$0A, the table at $04293E with the octave in
 * bits 11-13), restarts the modulation and asks for a key on (bit 5 of
 * +$01). Every frame it then steps the modulation, runs the music fade from
 * the header (music channels), and writes what the flags of +$01/+$00 ask
 * for: an instrument ($0416B0: release rates to $F, then the 25 bytes from
 * the table at +$0C), the panning ($041A14), the carrier levels ($041A9A),
 * registers queued by command $FA ($041996), the frequency when it changed
 * (four operator frequencies in channel 3's special mode), YM register $27
 * from +$1A, and the key off and on of a new note.
 *
 * Every YM2612 write is made as the original makes it: the Z80 bus
 * requested and polled, the Z80's busy flag ($A01FFD) read, the YM status
 * polled before the register and the value bytes, five NOPs after each, the
 * bus released. A busy Z80 never answered in any test: the rest of the
 * routine then goes to the 68000 code at the retry (snd_ch_resume).
 *
 * Registers. The routine leaves D7 as the original (the entries go on from
 * it) and D0 in the CPU exactly as the original leaves it: the next FM
 * channel can read it before writing it (MOVE.W D0,8(A6) after an
 * instrument request while the port is masked, $04198E), so D0 is carried
 * from the entry's caller through every FM channel (EXP-0049 stage D).
 * Other registers are put in the CPU only where 68000 code takes over and
 * reads them.
 *
 * Paths that never ran in any test (route, soak, extended soak) go to the
 * 68000 code: commands $F9 and $FD and the never-ran cases of $F2, $F4, $F7,
 * $FA, $FB, $FF at the dispatch (snd_ch_call68k); the rest of the routine
 * from $040F7A (gate not below the length), $041068 (fade in), $041A0A
 * (queued registers while masked) and every Z80-busy retry.
 */
#include "../native.h"
#include "sor2_snd.h"

enum {
    COMMANDS = 0x00041B74u,    /* the command table: word offsets from here */
    FREQUENCIES = 0x0004293Eu, /* 12 words */
    ATTENUATION = 0x0004291Au, /* volume to attenuation */
    CARRIERS = 0x00041A88u,    /* carrier operators per algorithm */
    Z80_BUSY = 0x00A01FFDu,
    R_AFTER_GATE_VOLUME = 0x00040EF8u,
    R_AFTER_VOLUME = 0x00041A96u,
    R_AFTER_RELEASE = 0x00041728u,
    R_AFTER_END = 0x00040F1Eu,
    R_AFTER_END_RELEASE = 0x00041D36u,
    R_AFTER_COMMAND = 0x00041B5Au,
};

/* D0 as the original leaves it. */
static inline void d0_b(snd_t *s, uint8_t v) { s->cpu->d[0] = nat_with_b(s->cpu->d[0], v); }
static inline void d0_w(snd_t *s, uint16_t v) { s->cpu->d[0] = nat_with_w(s->cpu->d[0], v); }
static inline uint16_t d0_wv(const snd_t *s) { return (uint16_t)s->cpu->d[0]; }
/* Other registers, for 68000 code that takes over. */
static inline void reg_b(snd_t *s, unsigned n, uint8_t v) { s->cpu->d[n] = nat_with_b(s->cpu->d[n], v); }
static inline void reg_w(snd_t *s, unsigned n, uint16_t v) { s->cpu->d[n] = nat_with_w(s->cpu->d[n], v); }
static inline void d7_b(snd_ch_t *c, uint8_t v) { c->d7 = nat_with_b(c->d7, v); }
static inline void d7_w(snd_ch_t *c, uint16_t v) { c->d7 = nat_with_w(c->d7, v); }

/*
 * Request the Z80 bus and wait for it (MOVE.W #$100; BTST #0; BNE), then
 * read the Z80's busy flag (BTST #7,$A01FFD; BEQ). False when busy: never
 * ran; the caller hands over at the retry.
 */
static bool ym_hold(snd_t *s) {
    snd_dev_w16(s, SND_BUSREQ, 0x0100u);
    s->cyc += 20u;
    for (;;) {
        const uint8_t held = snd_dev_r8(s, SND_BUSREQ);
        s->cyc += 20u;
        if ((held & 1u) == 0u) {
            s->cyc += 8u;
            break;
        }
        s->cyc += 10u;
    }
    const uint8_t busy = snd_dev_r8(s, Z80_BUSY);
    s->cyc += 20u;
    if ((busy & 0x80u) != 0u) {
        s->cyc += 8u;
        return false;
    }
    s->cyc += 10u;
    return true;
}

/* TST.B (A4); BMI until the YM2612 is ready, the write (an instruction of `time`), five NOPs. */
static void ym_put(snd_ch_t *c, uint32_t addr, uint8_t v, uint32_t time) {
    snd_t *s = c->s;
    for (;;) {
        const uint8_t status = snd_dev_r8(s, c->a4);
        s->cyc += 8u;
        if ((status & 0x80u) == 0u) {
            s->cyc += 8u;
            break;
        }
        s->cyc += 10u;
    }
    snd_dev_w8(s, addr, v);
    s->cyc += time + 5u * 4u;
}

/* Release the Z80 bus. */
static void ym_release(snd_t *s) {
    snd_dev_w16(s, SND_BUSREQ, 0x0000u);
    s->cyc += 20u;
}

/*
 * One YM2612 register write with the Z80 bus held: the register byte to
 * `port` by an instruction of `treg` cycles, the value to `port` + 1 by one
 * of `tval`. False when the Z80 was busy: nothing written.
 */
static bool ym_write(snd_ch_t *c, uint32_t port, uint8_t reg, uint32_t treg, uint8_t val, uint32_t tval) {
    if (!ym_hold(c->s)) return false;
    ym_put(c, port, reg, treg);
    ym_put(c, port + 1u, val, tval);
    ym_release(c->s);
    return true;
}

/* A key off (register $28, value header +$12: the channel) to part 1; MOVE.B $12(A5),1(A4). */
static bool key_off(snd_ch_t *c) {
    return ym_write(c, c->a4, 0x28u, 12u, snd_r8(c->s, SND_BASE + 0x12u), 20u);
}

/*
 * $041646: release rates of the four operators ($80 + channel, step 4) to
 * $FF, so the next notes start from silence. Leaves D0 = $FFFF.
 * `sp`, `ret`: its return address slot and value, for a hand-over. Returns
 * false when the rest went to the 68000 code.
 */
static bool fm_release(snd_ch_t *c, uint32_t sp, uint32_t ret) {
    snd_t *s = c->s;
    d7_w(c, (uint16_t)(c->d7 + 0x80u));
    s->cyc += 8u + 4u + 4u; /* ADD.W #$80,D7; MOVEQ #-1,D1; MOVEQ #3,D0 */
    s->cpu->d[1] = 0xFFFFFFFFu;
    for (uint32_t n = 3u;; n--) {
        if (SND_FORCE || !ym_hold(s)) {
            s->cpu->d[0] = n;
            snd_ch_resume(c, SND_FORCE ? 0x0004164Eu : 0x0004166Au, sp, ret);
            return false;
        }
        ym_put(c, c->a3, (uint8_t)c->d7, 8u);
        ym_put(c, c->a3 + 1u, 0xFFu, 12u);
        ym_release(s);
        d7_w(c, (uint16_t)(c->d7 + 4u));
        s->cyc += 4u;
        if (n == 0u) {
            s->cyc += 14u;
            break;
        }
        s->cyc += 10u;
    }
    s->cpu->d[0] = 0x0000FFFFu;
    d7_w(c, (uint16_t)(c->d7 - 0x90u));
    s->cyc += 8u + 16u;
    return true;
}

/*
 * $041A9A: the total levels of the four operators (registers $40 +
 * channel, step 4) from the instrument (+$10, from its byte 4); a carrier
 * (by the algorithm in +$19) gets D0.B + header +$00 (+ the fade +$70 with
 * bit 3 of +$01), $7F when it overflows. Nothing while an effect has the
 * port (bit 6 of +$01). Returns false when handed over.
 */
static bool fm_volume(snd_ch_t *c, uint32_t sp, uint32_t ret) {
    snd_t *s = c->s;
    const uint32_t a6 = c->a6;
    s->cyc += 16u;
    if ((snd_r8(s, a6 + 0x01u) & 0x40u) != 0u) {
        s->cyc += 10u + 16u;
        return true;
    }
    s->cyc += 12u;
    if (SND_FORCE) {
        snd_ch_resume(c, 0x00041AA4u, sp, ret);
        return false;
    }
    uint32_t a1 = snd_r32(s, a6 + 0x10u) + 4u;
    uint8_t carriers = nat_r8(s->cpu, CARRIERS + (snd_r8(s, a6 + 0x19u) & 7u));
    carriers = (uint8_t)((carriers >> 3) | (carriers << 5)); /* ROR.B #3 */
    uint8_t reg = (uint8_t)(0x40u + (uint8_t)c->d7);
    const uint8_t level = (uint8_t)s->cpu->d[0];
    s->cyc += 16u + 8u + 12u + 8u + 14u + 12u + 4u + 4u + 4u;
    for (uint32_t n = 3u;; n--) {
        uint8_t v = nat_r8(s->cpu, a1);
        a1 += 1u;
        s->cyc += 8u + 10u; /* MOVE.B (A1)+,D1; BTST #0,D2 */
        if ((carriers & 0x01u) == 0u) {
            s->cyc += 10u;
        } else {
            s->cyc += 8u + 4u + 12u;
            const unsigned sum = (unsigned)level + snd_r8(s, SND_BASE);
            v = (uint8_t)sum;
            bool full = sum > 0xFFu;
            if (full) {
                s->cyc += 10u;
            } else {
                s->cyc += 8u + 10u;
                full = (v & 0x80u) != 0u;
                if (full) {
                    s->cyc += 10u;
                } else {
                    s->cyc += 8u + 16u;
                    if ((snd_r8(s, a6 + 0x01u) & 0x08u) == 0u) {
                        s->cyc += 10u;
                    } else {
                        const unsigned faded = (unsigned)v + snd_r8(s, a6 + 0x70u);
                        v = (uint8_t)faded;
                        s->cyc += 8u + 12u;
                        full = faded > 0xFFu;
                        s->cyc += full ? 10u : 8u;
                    }
                    if (!full) {
                        s->cyc += 10u; /* BTST #7,D1 */
                        full = (v & 0x80u) != 0u;
                        s->cyc += full ? 8u : 10u;
                    }
                }
            }
            if (full) {
                v = 0x7Fu;
                s->cyc += 8u;
            }
        }
        if (!ym_hold(s)) {
            s->cpu->a[1] = a1;
            reg_b(s, 1u, v);
            reg_w(s, 2u, carriers);
            s->cpu->d[3] = n;
            s->cpu->d[4] = reg;
            snd_ch_resume(c, 0x00041B08u, sp, ret);
            return false;
        }
        ym_put(c, c->a3, reg, 8u);
        ym_put(c, c->a3 + 1u, v, 12u);
        ym_release(s);
        reg = (uint8_t)(reg + 4u);
        carriers = (uint8_t)((carriers << 1) | (carriers >> 7)); /* ROL.B #1 */
        s->cyc += 4u + 8u;
        if (n == 0u) {
            s->cyc += 14u;
            break;
        }
        s->cyc += 10u;
    }
    s->cyc += 16u;
    return true;
}

/*
 * $041CA4: the zero byte. A sub-sequence's return (+$22) continues there
 * (A0), on a music channel unless the header's bit 4 of +$0C. Otherwise the
 * channel is keyed off and turned off; an effect channel also releases its
 * operators ($041646) and hands the port back to the music channel under it
 * (A6 - $500: unmasked, instrument and frequency rewritten), clears its
 * request slot (header +$0D + channel - 1) and, on channel 3, resets
 * register $27 to $0F. `sp` is the slot of its return address ($040F1E).
 * Returns false when handed over.
 */
static bool fm_sequence_end(snd_ch_t *c, uint32_t sp) {
    snd_t *s = c->s;
    const uint32_t a6 = c->a6;
    const bool effect = (c->d7 & 0x80000000u) != 0u;
    const uint32_t back = snd_r32(s, a6 + 0x22u);
    s->cyc += 16u;
    if (back != 0u) {
        s->cyc += 8u + 10u;
        bool ret = effect;
        if (effect) {
            s->cyc += 10u;
        } else {
            s->cyc += 8u + 16u;
            ret = (snd_r8(s, SND_BASE + 0x0Cu) & 0x10u) == 0u;
            s->cyc += ret ? 8u : 10u;
        }
        if (ret) {
            c->a0 = back;
            s->cyc += 16u + 16u;
            return true;
        }
    } else {
        s->cyc += 10u;
    }
    s->cyc += 16u;
    if ((snd_r8(s, a6 + 0x01u) & 0x40u) != 0u) {
        s->cyc += 10u;
    } else {
        s->cyc += 8u;
        if (!key_off(c)) {
            snd_ch_resume(c, 0x00041CE2u, sp, R_AFTER_END);
            return false;
        }
    }
    snd_w8(s, a6, (uint8_t)(snd_r8(s, a6) | 0x10u));
    snd_w8(s, a6 + 0x1Au, 0x00u);
    s->cyc += 20u + 16u + 10u;
    if (!effect) {
        s->cyc += 10u + 16u;
        return true;
    }
    s->cyc += 12u + 18u;
    snd_w32(s, sp, R_AFTER_END); /* the outer return address, for a hand-over in $041646 */
    if (!fm_release(c, sp - 4u, R_AFTER_END_RELEASE)) return false;
    const uint32_t music = a6 - 0x500u;
    snd_w8(s, music + 0x01u, (uint8_t)((snd_r8(s, music + 0x01u) & ~0x40u) | 0x81u));
    const uint16_t d0w = (uint16_t)((uint16_t)c->d7 - 1u);
    snd_w8(s, SND_BASE + 0x0Du + (uint32_t)(int32_t)(int16_t)d0w, 0x00u);
    const uint8_t channel = (uint8_t)((uint8_t)c->d7 & 3u);
    s->cpu->d[0] = nat_with_b(nat_with_w(s->cpu->d[0], d0w), channel);
    s->cyc += 8u + 20u + 20u + 20u + 8u + 4u + 4u + 18u + 4u + 8u + 8u;
    if (channel != 2u) {
        s->cyc += 10u;
    } else {
        s->cyc += 8u;
        if (!ym_write(c, c->a4, 0x27u, 12u, 0x0Fu, 16u)) {
            snd_ch_resume(c, 0x00041D80u, sp, R_AFTER_END);
            return false;
        }
    }
    s->cyc += 16u;
    return true;
}

/* $041C3C ($F2): the detune +$20 from the next word (low byte first); +$77 cleared. */
static bool cmd_detune_peek(const snd_ch_t *c) {
    return nat_r8(c->s->cpu, c->a0 + 2u) != 0u; /* added to +$20: never ran */
}
static void cmd_detune(snd_ch_t *c) {
    snd_t *s = c->s;
    snd_w8(s, c->a6 + 0x77u, 0x00u);
    uint32_t d0 = nat_with_w(s->cpu->d[0],
                             (uint16_t)((nat_r8(s->cpu, c->a0 + 1u) << 8) | nat_r8(s->cpu, c->a0)));
    c->a0 += 2u;
    s->cyc += 16u + 12u + 22u + 8u + 8u + 18u + 8u; /* ..., BSR $041F00, CMPI.B #$80,D7 */
    if ((uint8_t)c->d7 < 0x80u) {
        s->cyc += 10u + 16u;
    } else {
        /* $041F06: scaled for a PSG latch (MULS #$10A; ASR.L #8) */
        const int32_t scaled = (int32_t)(int16_t)d0 * 0x10A;
        d0 = (uint32_t)(scaled >> 8);
        s->cyc += 8u + (38u + 2u * 6u + 4u) + 24u + 16u; /* MULS #$10A: six 01/10 pairs */
    }
    s->cpu->d[0] = d0;
    c->a0 += 1u; /* TST.B (A0)+: zero (peeked) */
    snd_w16(s, c->a6 + 0x20u, (uint16_t)d0);
    s->cyc += 8u + 8u + 12u + 16u;
}

/* $042002 ($F7): channel 3's operator offsets +$1C-$1F; on channel 3 they turn its special mode on (+$1A = $40). */
static bool cmd_special_peek(const snd_ch_t *c) {
    if (((uint8_t)c->d7 & 3u) != 2u) return false;
    for (uint32_t i = 0u; i < 4u; i++)
        if (nat_r8(c->s->cpu, c->a0 + i) != 0u) return false;
    return true; /* all zero: the mode off, never ran */
}
static void cmd_special(snd_ch_t *c) {
    snd_t *s = c->s;
    for (uint32_t i = 0u; i < 4u; i++) snd_w8(s, c->a6 + 0x1Cu + i, nat_r8(s->cpu, c->a0 + i));
    c->a0 += 4u;
    s->cyc += 8u + 4u * 12u + 4u + 8u + 8u;
    if (((uint8_t)c->d7 & 3u) != 2u) {
        s->cyc += 10u + 16u;
        return;
    }
    snd_w8(s, c->a6 + 0x1Au, 0x40u);
    s->cyc += 8u + 16u + 8u + 16u + 16u;
}

/* $041C74 ($FA): queue a register and its value (+$90 + 2 * +$7A) for $041996; bit 7 of +$00. */
static bool cmd_queue_peek(const snd_ch_t *c) {
    return snd_r16(c->s, c->a6 + 0x7Au) == 8u; /* queue full: never ran */
}
static void cmd_queue(snd_ch_t *c) {
    snd_t *s = c->s;
    const uint32_t a6 = c->a6;
    const uint8_t reg = nat_r8(s->cpu, c->a0);
    const uint8_t val = nat_r8(s->cpu, c->a0 + 1u);
    c->a0 += 2u;
    const uint16_t n = snd_r16(s, a6 + 0x7Au);
    const uint32_t at = a6 + 0x90u + (uint32_t)(int32_t)(int16_t)(uint16_t)(2u * n);
    snd_w8(s, at, reg);
    snd_w8(s, at + 1u, val);
    snd_w8(s, a6, (uint8_t)(snd_r8(s, a6) | 0x80u));
    snd_w16(s, a6 + 0x7Au, (uint16_t)(n + 1u));
    d0_b(s, reg);
    s->cyc += 16u + 8u + 8u + 8u + 8u + 12u + 4u + 8u + 8u + 8u + 20u + 16u + 16u;
}

/*
 * $041F0E ($FC): the LFO: +$8A-$8C from the next three bytes; register $22
 * = +$8A | 8; +$1B = +$8B | +$8C << 4 (AMS, FMS), written with the panning
 * to $B4 + channel. Returns false when handed over (`sp`: the JSR's slot).
 */
static bool cmd_lfo(snd_ch_t *c, uint32_t sp) {
    snd_t *s = c->s;
    const uint32_t a6 = c->a6;
    for (uint32_t i = 0u; i < 3u; i++) snd_w8(s, a6 + 0x8Au + i, nat_r8(s->cpu, c->a0 + i));
    c->a0 += 3u;
    const uint8_t lfo = (uint8_t)(snd_r8(s, a6 + 0x8Au) | 0x08u);
    d0_b(s, lfo);
    const bool masked = (snd_r8(s, a6 + 0x01u) & 0x40u) != 0u;
    s->cyc += 8u + 3u * 12u + 8u + 8u + 8u + 16u;
    if (masked) {
        s->cyc += 10u;
    } else {
        s->cyc += 8u;
        if (!ym_write(c, c->a4, 0x22u, 12u, lfo, 12u)) {
            s->cpu->a[1] = a6 + 0x8Bu;
            snd_ch_resume(c, 0x00041F46u, sp, R_AFTER_COMMAND);
            return false;
        }
    }
    const uint8_t sens = (uint8_t)(snd_r8(s, a6 + 0x8Bu) | (uint8_t)(snd_r8(s, a6 + 0x8Cu) << 4));
    d0_b(s, sens);
    snd_w8(s, a6 + 0x1Bu, sens);
    const uint8_t pan = snd_r8(s, a6 + 0x17u);
    const uint8_t value = (uint8_t)((((pan >> 2) | (pan << 6)) & 0xC0u) | sens);
    d7_b(c, (uint8_t)((uint8_t)c->d7 + 0xB4u));
    s->cyc += 8u + 8u + 14u + 4u + 12u + 12u + 10u + 8u + 4u + 8u + 16u;
    if (masked) {
        s->cyc += 10u;
    } else {
        s->cyc += 8u;
        if (!ym_write(c, c->a3, (uint8_t)c->d7, 8u, value, 12u)) {
            s->cpu->a[1] = a6 + 0x8Du;
            reg_b(s, 2u, value);
            snd_ch_resume(c, 0x00041FC2u, sp, R_AFTER_COMMAND);
            return false;
        }
    }
    d7_b(c, (uint8_t)((uint8_t)c->d7 - 0xB4u));
    s->cyc += 8u + 16u;
    return true;
}

/* A command byte ($F0-$FF) at $041B4C: the JSR through the table, natively when the case ran in a test. */
static void fm_command(snd_ch_t *c, uint8_t op) {
    snd_t *s = c->s;
    const uint32_t index = op - 0xF0u;
    const uint16_t word = nat_r16(s->cpu, COMMANDS + 2u * index);
    s->cyc += 8u + 4u + 14u + 22u; /* SUBI.B, ADD.W, MOVE.W (PC,D2.W), JSR (PC,D2.W) */
    bool native;
    switch (op) {
    case 0xF0u: case 0xF1u: case 0xF3u: case 0xF5u: case 0xF6u: case 0xF8u: case 0xFCu: case 0xFEu:
        native = true;
        break;
    case 0xF2u: native = !cmd_detune_peek(c); break;
    case 0xF4u: native = !snd_cmd_modulation_peek(c); break;
    case 0xF7u: native = !cmd_special_peek(c); break;
    case 0xFAu: native = !cmd_queue_peek(c); break;
    case 0xFBu: native = !snd_cmd_fm_volume_add_peek(c); break;
    case 0xFFu: native = !snd_cmd_extended_peek(c); break;
    default: native = false; break; /* $F9, $FD: never ran */
    }
    if (!native || SND_FORCE) {
        snd_ch_call68k(c, COMMANDS + (uint32_t)(int32_t)(int16_t)word, c->sp, word);
        return;
    }
    switch (op) {
    case 0xF0u: snd_cmd_instrument(c); break;
    case 0xF1u: snd_cmd_fm_volume(c); break;
    case 0xF2u: cmd_detune(c); break;
    case 0xF3u: snd_cmd_set_gate(c); break;
    case 0xF4u: snd_cmd_modulation(c); break;
    case 0xF5u: snd_cmd_loop_start(c); break;
    case 0xF6u: snd_cmd_loop_end(c, c->sp - 4u); break;
    case 0xF7u: cmd_special(c); break;
    case 0xF8u: snd_cmd_pan(c); break;
    case 0xFAu: cmd_queue(c); break;
    case 0xFBu: snd_cmd_fm_volume_add(c); break;
    case 0xFCu: (void)cmd_lfo(c, c->sp - 4u); break;
    case 0xFEu: snd_cmd_loop_exit(c); break;
    default: snd_cmd_extended(c); break; /* $FF */
    }
}

/* The key off of the rest path and of the gate ($040E84, $040FC0), unless an effect has the port. */
static bool fm_release_note(snd_ch_t *c, uint32_t busy_pc) {
    snd_t *s = c->s;
    s->cyc += 16u;
    if ((snd_r8(s, c->a6 + 0x01u) & 0x40u) != 0u) {
        s->cyc += 10u;
        return true;
    }
    s->cyc += 8u;
    if (!key_off(c)) {
        snd_ch_resume(c, busy_pc, c->sp, 0u);
        return false;
    }
    return true;
}

/*
 * The sequence when the note has ended ($040F06 to $041050). Returns false
 * when the routine has returned (the channel turned off, or handed over).
 */
static bool fm_read_sequence(snd_ch_t *c) {
    snd_t *s = c->s;
    const uint32_t a6 = c->a6;
    uint8_t op;
    for (;;) {
        c->a0 = snd_r32(s, a6 + 0x02u);
        op = nat_r8(s->cpu, c->a0);
        c->a0 += 1u;
        s->cyc += 16u + 4u + 8u + 8u;
        if (op >= 0xF0u) {
            s->cyc += 10u;
            fm_command(c, op);
        } else if (op == 0u) {
            s->cyc += 12u + 4u + 8u + 18u;
            if (!fm_sequence_end(c, c->sp - 4u)) return false;
            s->cyc += 10u;
        } else {
            break;
        }
        if (c->gone || s->cpu->faulted) return false;
        /* $041B5A: the channel turned off returns, else read on */
        s->cyc += 16u;
        snd_w32(s, a6 + 0x02u, c->a0);
        if ((snd_r8(s, a6) & 0x10u) != 0u) {
            d7_b(c, snd_r8(s, SND_BASE + 0x12u));
            s->cyc += 10u + 16u + 12u + 16u;
            return false;
        }
        s->cyc += 8u + 16u + 10u;
    }
    const uint8_t length = (uint8_t)(op & 0x7Fu);
    s->cyc += 12u + 4u + 10u + 12u; /* BCC.W, TST.B, BNE, BCLR #7,D2 */
    if ((op & 0x80u) != 0u) {
        /* $040F9E: a rest */
        s->cyc += 10u + 16u;
        if ((snd_r8(s, a6) & 0x02u) != 0u) {
            s->cyc += 10u;
        } else {
            const uint8_t phase = snd_r8(s, a6 + 0x74u);
            s->cyc += 12u + 16u;
            bool release = (phase & 0x10u) != 0u;
            if (release) {
                s->cyc += 10u;
            } else {
                s->cyc += 8u + 16u;
                release = (phase & 0x20u) == 0u;
                s->cyc += release ? 8u : 10u;
            }
            if (release) {
                s->cpu->d[2] = length; /* for a hand-over: MOVE.B D2,6(A6) follows */
                if (!fm_release_note(c, 0x00040FDCu)) return false;
                snd_w16(s, a6 + 0x08u, 0xFFFFu);
                s->cyc += 16u;
            }
            snd_w8(s, a6, (uint8_t)((snd_r8(s, a6) & ~0x04u) | 0x08u));
            s->cyc += 20u + 20u;
        }
        snd_w8(s, a6 + 0x06u, length);
        snd_w8(s, a6 + 0x07u, length);
        s->cyc += 12u + 12u;
    } else {
        /* $040F28: a note */
        const uint8_t note = nat_r8(s->cpu, c->a0);
        c->a0 += 1u;
        snd_w8(s, a6, (uint8_t)(snd_r8(s, a6) | 0x04u));
        const uint8_t last = snd_r8(s, a6 + 0x77u);
        snd_w8(s, a6 + 0x76u, last);
        snd_w8(s, a6 + 0x77u, note);
        s->cyc += 8u + 20u + 4u + 8u + 20u + 12u + 12u + 12u;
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
        }
        const uint16_t freq = nat_r16(s->cpu, FREQUENCIES + 2u * (note & 0x0Fu));
        snd_w16(s, a6 + 0x0Au, (uint16_t)(freq | ((uint16_t)(note & 0xF0u) << 7)));
        snd_w8(s, a6 + 0x06u, length);
        s->cpu->d[0] = 2u * (note & 0x0Fu);
        const uint8_t gate = snd_r8(s, a6 + 0x18u);
        s->cyc += 4u + 8u + 4u + 8u + 14u + 8u + 20u + 4u + 12u + 12u + 12u + 4u;
        if (length <= gate) {
            s->cyc += 8u;
            snd_ch_resume(c, 0x00040F7Au, c->sp, 0u); /* gate not below the length: never ran */
            return false;
        }
        snd_w8(s, a6 + 0x07u, (uint8_t)(length - gate));
        snd_w8(s, a6 + 0x01u, (uint8_t)(snd_r8(s, a6 + 0x01u) | 0x20u));
        s->cyc += 10u + 4u + 12u + 20u + 16u;
        if ((snd_r8(s, a6 + 0x74u) & 0x20u) == 0u) {
            s->cyc += 10u;
        } else {
            snd_w8(s, a6 + 0x01u, (uint8_t)(snd_r8(s, a6 + 0x01u) | 0x02u));
            s->cyc += 12u + 20u + 10u;
        }
    }
    /* $041034: a tie before carries over (bit 0); a tie ($FD) after the note */
    const uint8_t f0 = snd_r8(s, a6);
    snd_w8(s, a6, (uint8_t)(f0 & ~0x02u));
    s->cyc += 20u;
    if ((f0 & 0x02u) == 0u) {
        s->cyc += 10u;
    } else {
        snd_w8(s, a6, (uint8_t)(snd_r8(s, a6) | 0x01u));
        s->cyc += 8u + 20u;
    }
    s->cyc += 12u;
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

/* The music fade from the header (+$0C bit 1, +$08-$0A), $041060 to $0410F4. Returns false when handed over. */
static bool fm_fade(snd_ch_t *c) {
    snd_t *s = c->s;
    const uint32_t a6 = c->a6;
    const uint8_t flags = snd_r8(s, SND_BASE + 0x0Cu);
    s->cyc += 16u;
    if ((flags & 0x04u) != 0u) {
        s->cyc += 8u;
        snd_ch_resume(c, 0x00041068u, c->sp, 0u); /* fade in: never ran */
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
    d0_b(s, v);
    const uint8_t limit = snd_r8(s, SND_BASE + 0x09u);
    s->cyc += 8u + 12u + 16u + 12u + 12u;
    if (v >= limit) {
        snd_w8(s, a6 + 0x70u, limit);
        s->cyc += 8u + 20u + 16u;
        if ((snd_r8(s, SND_BASE + 0x0Cu) & 0x08u) == 0u) {
            /* faded out: the channel off, the driver paused */
            snd_w32(s, a6 + 0x22u, 0u);
            snd_w8(s, a6, (uint8_t)(snd_r8(s, a6) | 0x10u));
            snd_w8(s, SND_BASE + 0x0Cu, (uint8_t)(snd_r8(s, SND_BASE + 0x0Cu) | 0x01u));
            s->cyc += 8u + 24u + 20u + 20u + 10u;
            return true;
        }
    }
    s->cyc += 10u; /* BCS or BNE to $0410E8 */
    snd_w8(s, a6 + 0x71u, snd_r8(s, SND_BASE + 0x0Au));
    snd_w8(s, a6 + 0x01u, (uint8_t)(snd_r8(s, a6 + 0x01u) | 0x02u));
    s->cyc += 20u + 20u;
    return true;
}

/*
 * $0416B0: an instrument requested (bit 0 of +$01): unless an effect has
 * the port, a key off when the release volume is on (bit 5 of +$74 without
 * bit 4), the release rates to $FF ($041646), then registers $30-$8C (four
 * operators each: 4 bytes, the levels skipped, 16 bytes) and $B0 (+$19)
 * from the instrument's 25 bytes at +$0C + 25 * +$14 (kept in +$10); the
 * panning and the levels asked for. Then ($041984) with bit 7 of +$01,
 * +$08 = D0.W. Returns false when handed over.
 */
static bool fm_instrument(snd_ch_t *c) {
    snd_t *s = c->s;
    const uint32_t a6 = c->a6;
    s->cyc += 16u;
    if ((snd_r8(s, a6 + 0x01u) & 0x40u) != 0u) {
        s->cyc += 10u;
    } else {
        const uint8_t phase = snd_r8(s, a6 + 0x74u);
        s->cyc += 12u + 16u;
        if ((phase & 0x20u) == 0u) {
            s->cyc += 10u;
        } else {
            s->cyc += 8u + 16u;
            if ((phase & 0x10u) != 0u) {
                s->cyc += 10u;
            } else {
                s->cyc += 8u;
                if (!key_off(c)) {
                    snd_ch_resume(c, 0x000416E6u, c->sp, 0u);
                    return false;
                }
            }
        }
        s->cyc += 18u;
        if (!fm_release(c, c->sp - 4u, R_AFTER_RELEASE)) return false;
        const uint32_t at = snd_r32(s, a6 + 0x0Cu) + (uint32_t)(int32_t)(int16_t)(uint16_t)(25u * snd_r8(s, a6 + 0x14u));
        snd_w32(s, a6 + 0x10u, at);
        const uint32_t mul = 38u + 2u * 3u + 4u; /* MULU #$19: three bits set */
        s->cyc += 4u + 12u + 16u + mul + 12u + 16u + 10u + 8u; /* ..., BRA.S, ADD.W #$30,D7 */
        c->a0 = at;
        d7_w(c, (uint16_t)(c->d7 + 0x30u));
        /* $30-$3C, then $50-$8C after skipping the levels */
        for (uint32_t k = 0u; k < 20u; k++) {
            if (k == 4u) {
                c->a0 += 4u;
                d7_w(c, (uint16_t)(c->d7 + 0x10u));
                s->cyc += 8u + 4u + 8u; /* ADDQ.L #4,A0; MOVEQ #$F,D5; ADD.W #$10,D7 */
            }
            const uint8_t v = nat_r8(s->cpu, c->a0);
            c->a0 += 1u;
            s->cyc += 8u;
            if (!ym_hold(s)) {
                static const uint32_t retry[4] = { 0x00041766u, 0x000417C0u, 0x0004181Au, 0x00041874u };
                reg_b(s, 1u, v);
                if (k >= 4u) reg_w(s, 5u, (uint16_t)(19u - k));
                snd_ch_resume(c, k < 4u ? retry[k] : 0x000418D6u, c->sp, 0u);
                return false;
            }
            ym_put(c, c->a3, (uint8_t)c->d7, 8u);
            ym_put(c, c->a3 + 1u, v, 12u);
            ym_release(s);
            d7_w(c, (uint16_t)(c->d7 + 4u));
            s->cyc += 4u;
            if (k >= 4u) s->cyc += k == 19u ? 14u : 10u; /* DBF D5 */
        }
        d7_w(c, (uint16_t)(c->d7 - 0x90u));
        const uint8_t algorithm = nat_r8(s->cpu, c->a0);
        c->a0 += 1u;
        snd_w8(s, a6 + 0x19u, algorithm);
        d7_w(c, (uint16_t)(c->d7 + 0xB0u));
        s->cyc += 8u + 8u + 12u + 8u;
        if (!ym_write(c, c->a3, (uint8_t)c->d7, 8u, algorithm, 12u)) {
            reg_b(s, 1u, algorithm);
            snd_ch_resume(c, 0x00041940u, c->sp, 0u);
            return false;
        }
        d7_w(c, (uint16_t)(c->d7 - 0xB0u));
        snd_w8(s, a6 + 0x01u, (uint8_t)(snd_r8(s, a6 + 0x01u) | 0x06u));
        s->cyc += 8u + 20u;
    }
    /* $041984 */
    const uint8_t f1 = snd_r8(s, a6 + 0x01u);
    snd_w8(s, a6 + 0x01u, (uint8_t)(f1 & ~0x80u));
    s->cyc += 20u;
    if ((f1 & 0x80u) == 0u) {
        s->cyc += 10u;
    } else {
        snd_w16(s, a6 + 0x08u, d0_wv(s));
        s->cyc += 12u + 12u + 10u;
    }
    return true;
}

/* $041996: the registers queued by $FA (+$90, +$7A pairs), written; the queue emptied. Returns false when handed over. */
static bool fm_queued(snd_ch_t *c) {
    snd_t *s = c->s;
    const uint32_t a6 = c->a6;
    s->cyc += 16u;
    if ((snd_r8(s, a6 + 0x01u) & 0x40u) != 0u) {
        s->cyc += 10u;
        snd_ch_resume(c, 0x00041A0Au, c->sp, 0u); /* masked: never ran */
        return false;
    }
    uint16_t n = (uint16_t)(snd_r16(s, a6 + 0x7Au) - 1u);
    uint32_t a1 = a6 + 0x90u;
    s->cyc += 8u + 12u + 4u + 8u;
    for (;;) {
        if (!ym_hold(s)) {
            s->cpu->a[1] = a1;
            reg_w(s, 2u, n);
            snd_ch_resume(c, 0x000419C4u, c->sp, 0u);
            return false;
        }
        ym_put(c, c->a3, nat_r8(s->cpu, a1), 12u);
        ym_put(c, c->a3 + 1u, nat_r8(s->cpu, a1 + 1u), 16u);
        ym_release(s);
        a1 += 2u;
        if (n == 0u) {
            s->cyc += 14u;
            break;
        }
        n--;
        s->cyc += 10u;
    }
    snd_w16(s, a6 + 0x7Au, 0u);
    s->cyc += 16u + 10u + 10u;
    return true;
}

/* $041A14: the panning and LFO sensitivity to $B4 + channel (+$17 rotated right 2, | +$1B). */
static bool fm_pan(snd_ch_t *c) {
    snd_t *s = c->s;
    const uint32_t a6 = c->a6;
    const uint8_t pan = snd_r8(s, a6 + 0x17u);
    const uint8_t value = (uint8_t)(((pan >> 2) | (pan << 6)) | snd_r8(s, a6 + 0x1Bu));
    d7_b(c, (uint8_t)((uint8_t)c->d7 + 0xB4u));
    s->cyc += 12u + 10u + 12u + 8u + 16u;
    if ((snd_r8(s, a6 + 0x01u) & 0x40u) != 0u) {
        s->cyc += 10u;
    } else {
        s->cyc += 8u;
        if (!ym_write(c, c->a3, (uint8_t)c->d7, 8u, value, 12u)) {
            reg_b(s, 2u, value);
            snd_ch_resume(c, 0x00041A46u, c->sp, 0u);
            return false;
        }
    }
    d7_b(c, (uint8_t)((uint8_t)c->d7 - 0xB4u));
    s->cyc += 8u + 10u;
    return true;
}

/*
 * $04111C: the frequency +$0A + detune +$20 + modulation +$7C, written
 * when it changed and an effect does not have the port: to $A4/$A0 +
 * channel, or in channel 3's special mode (+$1A) as four operator
 * frequencies offset by +$1C-$1F. Returns false when handed over.
 */
static bool fm_frequency(snd_ch_t *c) {
    snd_t *s = c->s;
    const uint32_t a6 = c->a6;
    const uint16_t freq = (uint16_t)(snd_r16(s, a6 + 0x0Au) + snd_r16(s, a6 + 0x20u) + snd_r16(s, a6 + 0x7Cu));
    d0_w(s, freq);
    s->cyc += 12u + 12u + 12u + 12u;
    if (freq == snd_r16(s, a6 + 0x08u)) {
        s->cyc += 10u;
        return true;
    }
    snd_w16(s, a6 + 0x08u, freq);
    s->cyc += 12u + 12u + 16u;
    if ((snd_r8(s, a6 + 0x01u) & 0x40u) != 0u) {
        s->cyc += 10u;
        return true;
    }
    s->cyc += 12u + 12u;
    bool special = false;
    if (snd_r8(s, a6 + 0x1Au) == 0u) {
        s->cyc += 10u;
    } else {
        s->cyc += 12u + 4u + 8u + 8u;
        special = ((uint8_t)c->d7 & 3u) == 2u;
        s->cyc += special ? 12u : 10u;
    }
    if (special) {
        /* $041154: operators 4, 3, 2, 1 of channel 3 */
        static const uint8_t regs[4][2] = { { 0xA6u, 0xA2u }, { 0xACu, 0xA8u }, { 0xAEu, 0xAAu }, { 0xADu, 0xA9u } };
        static const uint32_t retry[4][2] = { { 0x00041180u, 0x000411D8u }, { 0x0004123Au, 0x00041292u },
                                              { 0x000412F4u, 0x0004134Cu }, { 0x000413AEu, 0x00041406u } };
        s->cyc += 8u + 4u;
        for (uint32_t k = 0u; k < 4u; k++) {
            const uint8_t offset = snd_r8(s, a6 + 0x1Cu + k);
            const uint16_t f = (uint16_t)(freq + offset);
            s->cyc += 4u + 8u + 4u + 4u + 22u;
            for (uint32_t half = 0u; half < 2u; half++) {
                const uint8_t v = half == 0u ? (uint8_t)(f >> 8) : (uint8_t)f;
                if (!ym_write(c, c->a3, regs[k][half], 12u, v, 12u)) {
                    c->a0 = a6 + 0x1Du + k;
                    reg_w(s, 1u, f);
                    s->cpu->d[2] = offset;
                    /* LSR.W #8 (first and last pair) or ROR.W #8: the byte written is the same */
                    reg_w(s, 3u, (k == 1u || k == 2u) ? (uint16_t)((f >> 8) | (f << 8)) : (uint16_t)(f >> 8));
                    snd_ch_resume(c, retry[k][half], c->sp, 0u);
                    return false;
                }
            }
        }
        c->a0 = a6 + 0x20u;
        s->cyc += 10u;
        return true;
    }
    /* $041446 */
    const uint16_t swapped = (uint16_t)((freq >> 8) | (freq << 8));
    d0_w(s, swapped);
    d7_b(c, (uint8_t)((uint8_t)c->d7 + 0xA4u));
    s->cyc += 4u + 22u + 8u;
    if (!ym_write(c, c->a3, (uint8_t)c->d7, 8u, (uint8_t)swapped, 12u)) {
        reg_w(s, 1u, freq);
        snd_ch_resume(c, 0x0004146Au, c->sp, 0u);
        return false;
    }
    d7_b(c, (uint8_t)((uint8_t)c->d7 - 4u));
    s->cyc += 4u;
    if (!ym_write(c, c->a3, (uint8_t)c->d7, 8u, (uint8_t)freq, 12u)) {
        reg_w(s, 1u, freq);
        snd_ch_resume(c, 0x000414C2u, c->sp, 0u);
        return false;
    }
    d7_b(c, (uint8_t)((uint8_t)c->d7 - 0xA0u));
    s->cyc += 8u;
    return true;
}

/*
 * $041500 to the RTS: register $27 = +$1A; for a new note (bit 5 of +$01)
 * a key off first when the release volume is on and the note is not tied
 * over, then the key on (header +$12 | $F0), unless an effect has the
 * port. D7.B = header +$12.
 */
static void fm_key_on(snd_ch_t *c) {
    snd_t *s = c->s;
    const uint32_t a6 = c->a6;
    if (!ym_write(c, c->a4, 0x27u, 12u, snd_r8(s, a6 + 0x1Au), 20u)) {
        snd_ch_resume(c, 0x0004151Cu, c->sp, 0u);
        return;
    }
    const uint8_t f1 = snd_r8(s, a6 + 0x01u);
    snd_w8(s, a6 + 0x01u, (uint8_t)(f1 & ~0x20u));
    s->cyc += 20u;
    if ((f1 & 0x20u) == 0u) {
        s->cyc += 10u;
    } else {
        const uint8_t on = (uint8_t)(snd_r8(s, SND_BASE + 0x12u) | 0xF0u);
        s->cyc += 12u + 12u + 8u + 16u;
        bool key = true;
        if ((snd_r8(s, a6 + 0x74u) & 0x20u) == 0u) {
            s->cyc += 10u;
        } else {
            s->cyc += 8u + 16u;
            if ((snd_r8(s, a6) & 0x01u) != 0u) {
                s->cyc += 10u;
                key = false;
            } else {
                s->cyc += 12u + 16u;
                if ((snd_r8(s, a6 + 0x01u) & 0x40u) != 0u) {
                    s->cyc += 10u;
                } else {
                    s->cyc += 8u;
                    if (!key_off(c)) {
                        reg_b(s, 6u, on);
                        snd_ch_resume(c, 0x000415A2u, c->sp, 0u);
                        return;
                    }
                }
            }
        }
        if (key) {
            s->cyc += 16u;
            if ((snd_r8(s, a6 + 0x01u) & 0x40u) != 0u) {
                s->cyc += 10u;
            } else {
                s->cyc += 8u;
                if (!ym_write(c, c->a4, 0x28u, 12u, on, 12u)) {
                    reg_b(s, 6u, on);
                    snd_ch_resume(c, 0x00041604u, c->sp, 0u);
                    return;
                }
            }
        }
    }
    d7_b(c, snd_r8(s, SND_BASE + 0x12u));
    s->cyc += 12u + 16u;
}

/* $040E46 */
void snd_fm_channel(snd_t *s, uint32_t block, uint32_t d7, uint32_t a3, uint32_t a4) {
    snd_ch_t ch = { .s = s, .a6 = block, .a0 = s->cpu->a[0], .d7 = d7, .a3 = a3, .a4 = a4,
                    .sp = s->sp - 4u, .gone = false };
    snd_ch_t *c = &ch;
    const uint32_t a6 = block;
    snd_w8(s, SND_BASE + 0x12u, (uint8_t)d7);
    s->cyc += 12u + 16u;
    if ((snd_r8(s, a6) & 0x10u) != 0u) {
        s->cyc += 8u + 16u; /* the channel off: RTS */
        return;
    }
    s->cyc += 10u + 10u; /* BEQ, BTST #2,D7 */
    if ((d7 & 0x04u) != 0u) {
        d7_w(c, (uint16_t)(d7 - 4u));
        s->cyc += 8u + 4u;
    } else {
        s->cyc += 10u;
    }
    /* the gate: the note released when it runs out, unless tied */
    const uint8_t gate = (uint8_t)(snd_r8(s, a6 + 0x07u) - 1u);
    snd_w8(s, a6 + 0x07u, gate);
    s->cyc += 16u;
    if (gate != 0u) {
        s->cyc += 10u;
    } else {
        s->cyc += 12u + 16u;
        if ((snd_r8(s, a6) & 0x02u) != 0u) {
            s->cyc += 10u;
        } else {
            snd_w8(s, a6, (uint8_t)(snd_r8(s, a6) & ~0x04u));
            s->cyc += 12u + 20u + 16u;
            if ((snd_r8(s, a6 + 0x74u) & 0x20u) == 0u) {
                s->cyc += 8u;
                if (!fm_release_note(c, 0x00040EA0u)) goto out;
                s->cyc += 10u;
            } else {
                /* $040EE0: the carriers at the release volume */
                const uint8_t index = (uint8_t)((uint8_t)(snd_r8(s, a6 + 0x16u) + snd_r8(s, a6 + 0x73u)) >> 1);
                s->cpu->d[0] = nat_r8(s->cpu, ATTENUATION + index);
                s->cyc += 10u + 4u + 12u + 12u + 8u + 8u + 14u + 18u;
                if (!fm_volume(c, c->sp - 4u, R_AFTER_GATE_VOLUME)) goto out;
            }
        }
    }
    if (SND_FORCE && ((uint8_t)c->d7 & 1u) != 0u) {
        snd_ch_resume(c, 0x00040EF8u, c->sp, 0u);
        goto out;
    }
    /* $040EF8: the note */
    const uint8_t left = (uint8_t)(snd_r8(s, a6 + 0x06u) - 1u);
    snd_w8(s, a6 + 0x06u, left);
    s->cyc += 16u;
    if (left != 0u) {
        s->cyc += 10u;
    } else {
        snd_w8(s, a6, (uint8_t)(snd_r8(s, a6) & 0xF2u));
        s->cyc += 12u + 20u;
        if (!fm_read_sequence(c)) goto out;
    }
    /* $041054: modulation, fade */
    s->cyc += 18u;
    snd_mod_step(c);
    s->cyc += 10u; /* BTST #31,D7 */
    if ((c->d7 & 0x80000000u) != 0u) {
        s->cyc += 10u;
    } else {
        s->cyc += 12u;
        if (!fm_fade(c)) goto out;
    }
    /* $0410F4: what +$01 and +$00 ask for */
    if ((snd_r8(s, a6 + 0x01u) & 0x01u) != 0u) {
        snd_w8(s, a6 + 0x01u, (uint8_t)(snd_r8(s, a6 + 0x01u) & ~0x01u));
        s->cyc += 20u + 10u;
        if (!fm_instrument(c)) goto out; /* back by its BEQ.W or BRA.W */
    } else {
        s->cyc += 20u + 12u;
    }
    if ((snd_r8(s, a6 + 0x01u) & 0x04u) != 0u) {
        snd_w8(s, a6 + 0x01u, (uint8_t)(snd_r8(s, a6 + 0x01u) & ~0x04u));
        s->cyc += 20u + 10u;
        if (!fm_pan(c)) goto out;
    } else {
        s->cyc += 20u + 12u;
    }
    if ((snd_r8(s, a6 + 0x01u) & 0x02u) != 0u) {
        snd_w8(s, a6 + 0x01u, (uint8_t)(snd_r8(s, a6 + 0x01u) & ~0x02u));
        d0_b(s, snd_r8(s, a6 + 0x15u));
        s->cyc += 20u + 10u + 12u + 18u;
        if (!fm_volume(c, c->sp - 4u, R_AFTER_VOLUME)) goto out;
        s->cyc += 10u; /* BRA.W $041112 */
    } else {
        s->cyc += 20u + 12u;
    }
    if ((snd_r8(s, a6) & 0x80u) != 0u) {
        snd_w8(s, a6, (uint8_t)(snd_r8(s, a6) & ~0x80u));
        s->cyc += 20u + 10u;
        if (!fm_queued(c)) goto out;
    } else {
        s->cyc += 20u + 12u;
    }
    if (!fm_frequency(c)) goto out;
    if (SND_FORCE) {
        snd_ch_resume(c, 0x00041500u, c->sp, 0u);
        goto out;
    }
    fm_key_on(c);
out:
    if (!c->gone) {
        s->cpu->d[7] = c->d7;
        s->cpu->a[0] = c->a0;
    }
}
