/*
 * $04262E: the sample (DAC) channel of the sound driver for one frame
 * (EXP-0049), with A6 = $FFA514, A3 = YM2612 part 2 ($A04002), A4 = part 1
 * ($A04000) and D7 = 6 (FM channel 6, whose DAC the Z80 plays).
 *
 * It counts down the gate and the note; when the note ends it reads the
 * sequence: commands through the table at $04285A, a zero byte ($04289A:
 * a sub-sequence's end), a rest (bit 7), or a sample number (+$0A) with
 * its length. Every frame it runs the music fade from the header flags
 * and, when bit 2 of +$01 was set by the panning command, writes the
 * panning (+$17 rotated right 2) to YM register $B6. A new note starts the
 * sample: unless an effect has the port (bit 6 of +$01), the channel is
 * tied, faded past $20 or muted (+$19), the request $80 + +$14 is written
 * to Z80 RAM $1FFF with the Z80 bus held.
 *
 * Paths that never ran in any test (route and soak) go to the 68000 code:
 * commands $F2, $F7, $F9, $FC, $FD, $FF and the never-ran cases of $F4,
 * $FA and $FB at the dispatch; the rest of the routine from $04263A,
 * $04269A, $0426D4, $0427F4, $042854, $0428AE and $0428DE.
 */
#include "../native.h"
#include "sor2_snd.h"

enum {
    COMMANDS = 0x0004285Au,
    R_AFTER_END = 0x00042670u,
    R_AFTER_COMMAND = 0x00042844u,
    Z80_BUSY = 0x00A01FFDu,
    Z80_REQUEST = 0x00A01FFFu,
};

/* Request the Z80 bus and wait for it (MOVE.W #$100; BTST #0; BNE). */
static void bus_hold(snd_t *s) {
    snd_dev_w16(s, SND_BUSREQ, 0x0100u);
    s->cyc += 20u;
    for (;;) {
        const uint8_t held = snd_dev_r8(s, SND_BUSREQ);
        s->cyc += 20u;
        if ((held & 1u) == 0u) {
            s->cyc += 8u;
            return;
        }
        s->cyc += 10u;
    }
}

/* Wait while the YM2612 is busy (TST.B (A4); BMI). */
static void ym_wait(snd_t *s, uint32_t port) {
    for (;;) {
        const uint8_t status = snd_dev_r8(s, port);
        s->cyc += 8u;
        if ((status & 0x80u) == 0u) {
            s->cyc += 8u;
            return;
        }
        s->cyc += 10u;
    }
}

/*
 * $0428B6 ($FA): write the next two bytes to YM2612 part 1 (register,
 * value) with the Z80 bus held. Returns false when the Z80 was busy (the
 * retry never ran: the rest of the routine went to the 68000 code).
 */
static bool cmd_ym_write(snd_ch_t *c, uint32_t sp) {
    snd_t *s = c->s;
    const uint8_t reg = nat_r8(s->cpu, c->a0);
    const uint8_t val = nat_r8(s->cpu, c->a0 + 1u);
    c->a0 += 2u;
    s->cyc += 8u + 8u + 16u + 8u; /* the BNE to the RTS (port masked) never ran: peeked */
    bus_hold(s);
    const uint8_t busy = snd_dev_r8(s, Z80_BUSY);
    s->cyc += 20u;
    if ((busy & 0x80u) != 0u) {
        s->cyc += 8u;
        s->cpu->d[0] = reg;
        s->cpu->d[1] = val;
        snd_ch_resume(c, 0x000428DEu, sp, R_AFTER_COMMAND);
        return false;
    }
    s->cyc += 10u;
    ym_wait(s, c->a4);
    snd_dev_w8(s, c->a4, reg);
    s->cyc += 8u + 5u * 4u;
    ym_wait(s, c->a4);
    snd_dev_w8(s, c->a4 + 1u, val);
    s->cyc += 12u + 5u * 4u;
    snd_dev_w16(s, SND_BUSREQ, 0x0000u);
    s->cyc += 20u + 16u;
    return true;
}

/* A command byte at $042836 through the table, natively when it ran in a test. */
static void dac_command(snd_ch_t *c, uint8_t op) {
    snd_t *s = c->s;
    const uint32_t index = op - 0xF0u;
    const uint16_t word = nat_r16(s->cpu, COMMANDS + 2u * index);
    s->cyc += 8u + 4u + 14u + 22u;
    bool native;
    switch (op) {
    case 0xF0u: case 0xF1u: case 0xF3u: case 0xF5u: case 0xF6u: case 0xF8u: case 0xFEu: native = true; break;
    case 0xF4u: native = !snd_cmd_modulation_peek(c); break;
    case 0xFAu: native = (snd_r8(s, c->a6 + 0x01u) & 0x40u) == 0u; break;
    case 0xFBu: native = !snd_cmd_fm_volume_add_peek(c); break;
    default: native = false; break; /* $F2, $F7, $F9, $FC, $FD, $FF: never ran */
    }
    if (!native || SND_FORCE) {
        snd_ch_call68k(c, COMMANDS + (uint32_t)(int32_t)(int16_t)word, c->sp, word);
        return;
    }
    switch (op) {
    case 0xF0u: snd_cmd_instrument(c); break;
    case 0xF1u: snd_cmd_fm_volume(c); break;
    case 0xF3u: snd_cmd_set_gate(c); break;
    case 0xF4u: snd_cmd_modulation(c); break;
    case 0xF5u: snd_cmd_loop_start(c); break;
    case 0xF6u: snd_cmd_loop_end(c, c->sp - 4u); break;
    case 0xF8u: snd_cmd_pan(c); break;
    case 0xFAu: (void)cmd_ym_write(c, c->sp - 4u); break;
    case 0xFBu: snd_cmd_fm_volume_add(c); break;
    default: snd_cmd_loop_exit(c); break; /* $FE */
    }
}

/* $04289A: a zero byte: a sub-sequence's end (A0 = +$22) unless none or the header's bit 4. */
static void dac_sequence_end(snd_ch_t *c, uint32_t sp) {
    snd_t *s = c->s;
    s->cyc += 16u;
    if (snd_r32(s, c->a6 + 0x22u) == 0u || (snd_r8(s, SND_BASE + 0x0Cu) & 0x10u) != 0u) {
        s->cyc += snd_r32(s, c->a6 + 0x22u) == 0u ? 10u : 8u + 16u + 10u;
        snd_ch_resume(c, 0x000428AEu, sp, R_AFTER_END); /* the channel off: never ran */
        return;
    }
    c->a0 = snd_r32(s, c->a6 + 0x22u);
    s->cyc += 8u + 16u + 8u + 16u + 16u;
}

/* The sequence when the note has ended ($042652 to $0426CC). Returns false when the routine has returned. */
static bool dac_read_sequence(snd_ch_t *c) {
    snd_t *s = c->s;
    const uint32_t a6 = c->a6;
    for (;;) {
        c->a0 = snd_r32(s, a6 + 0x02u);
        const uint8_t op = nat_r8(s->cpu, c->a0);
        c->a0 += 1u;
        s->cyc += 16u + 4u + 8u + 8u;
        if (op >= 0xF0u) {
            s->cyc += 10u;
            dac_command(c, op);
        } else if (op == 0u) {
            s->cyc += 12u + 4u + 8u + 18u;
            dac_sequence_end(c, c->sp - 4u);
            if (c->gone) return false;
            s->cyc += 10u;
        } else {
            break;
        }
        if (c->gone || s->cpu->faulted) return false;
        s->cyc += 16u; /* $042844: BTST #4,(A6) */
        if ((snd_r8(s, a6) & 0x10u) != 0u) {
            s->cyc += 10u;
            snd_ch_resume(c, 0x00042854u, c->sp, 0u); /* turned off by a command: never ran */
            return false;
        }
        snd_w32(s, a6 + 0x02u, c->a0);
        s->cyc += 8u + 16u + 10u;
    }
    const uint8_t op = nat_r8(s->cpu, c->a0 - 1u);
    const uint8_t length = (uint8_t)(op & 0x7Fu);
    s->cyc += 12u + 4u + 10u + 12u; /* BCC.W, TST.B, BNE, BCLR #7,D2 */
    if ((op & 0x80u) != 0u) {
        /* $0426B4: a rest */
        snd_w8(s, a6, (uint8_t)((snd_r8(s, a6) | 0x08u) & ~0x04u));
        snd_w8(s, a6 + 0x06u, length);
        snd_w8(s, a6 + 0x07u, length);
        snd_w32(s, a6 + 0x02u, c->a0);
        s->cyc += 10u + 20u + 20u + 12u + 12u + 16u;
        return true;
    }
    /* $04267A: a sample */
    snd_w8(s, a6, (uint8_t)((snd_r8(s, a6) & ~0x08u) | 0x04u));
    const uint8_t sample = nat_r8(s->cpu, c->a0);
    c->a0 += 1u;
    snd_w16(s, a6 + 0x0Au, sample);
    snd_w8(s, a6 + 0x06u, length);
    const uint8_t gate = snd_r8(s, a6 + 0x18u);
    s->cyc += 8u + 20u + 20u + 4u + 8u + 12u + 12u + 12u + 4u;
    if (length <= gate) {
        s->cyc += 8u;
        s->cpu->d[2] = length;
        s->cpu->d[6] = gate;
        snd_ch_resume(c, 0x0004269Au, c->sp, 0u); /* never ran */
        return false;
    }
    snd_w8(s, a6 + 0x07u, (uint8_t)(length - gate));
    snd_w32(s, a6 + 0x02u, c->a0);
    snd_w8(s, a6 + 0x01u, (uint8_t)(snd_r8(s, a6 + 0x01u) | 0x20u));
    s->cyc += 10u + 4u + 12u + 16u + 20u + 10u;
    return true;
}

/* The fade from the header flags ($0426CC to $042760). Returns false when handed over. */
static bool dac_fade(snd_ch_t *c) {
    snd_t *s = c->s;
    const uint32_t a6 = c->a6;
    const uint8_t flags = snd_r8(s, SND_BASE + 0x0Cu);
    s->cyc += 16u;
    if ((flags & 0x04u) != 0u) {
        s->cyc += 8u;
        snd_ch_resume(c, 0x000426D4u, c->sp, 0u); /* fade in: never ran */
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
    if (v >= limit) {
        snd_w8(s, a6 + 0x70u, limit);
        s->cyc += 8u + 20u + 16u;
        if ((snd_r8(s, SND_BASE + 0x0Cu) & 0x08u) == 0u) {
            snd_w32(s, a6 + 0x22u, 0u);
            snd_w8(s, a6, (uint8_t)(snd_r8(s, a6) | 0x10u));
            snd_w8(s, SND_BASE + 0x0Cu, (uint8_t)(snd_r8(s, SND_BASE + 0x0Cu) | 0x01u));
            s->cyc += 8u + 24u + 20u + 20u + 10u;
            return true;
        }
    }
    s->cyc += 10u; /* BCS or BNE to $042754 */
    snd_w8(s, a6 + 0x71u, snd_r8(s, SND_BASE + 0x0Au));
    snd_w8(s, a6 + 0x01u, (uint8_t)(snd_r8(s, a6 + 0x01u) | 0x02u));
    s->cyc += 20u + 20u;
    return true;
}

/*
 * $0427C6: the panning to YM register $B4 + D7 (D7.B = 2: $B6) when an
 * effect does not have the port. Returns false when handed over.
 */
static bool dac_pan(snd_ch_t *c, uint8_t d7) {
    snd_t *s = c->s;
    const uint8_t pan = snd_r8(s, c->a6 + 0x17u);
    const uint8_t value = (uint8_t)((pan >> 2) | (pan << 6));
    const uint8_t reg = (uint8_t)(d7 + 0xB4u);
    s->cyc += 12u + 10u + 8u + 16u;
    if ((snd_r8(s, c->a6 + 0x01u) & 0x40u) != 0u) {
        s->cyc += 10u;
    } else {
        s->cyc += 8u;
        bus_hold(s);
        const uint8_t busy = snd_dev_r8(s, Z80_BUSY);
        s->cyc += 20u;
        if ((busy & 0x80u) != 0u) {
            s->cyc += 8u;
            s->cpu->d[2] = value;
            c->d7 = nat_with_b(c->d7, reg);
            snd_ch_resume(c, 0x000427F4u, c->sp, 0u); /* Z80 busy: never ran */
            return false;
        }
        s->cyc += 10u;
        ym_wait(s, c->a4);
        snd_dev_w8(s, c->a3, reg);
        s->cyc += 8u + 5u * 4u;
        ym_wait(s, c->a4);
        snd_dev_w8(s, c->a3 + 1u, value);
        s->cyc += 12u + 5u * 4u;
        snd_dev_w16(s, SND_BUSREQ, 0x0000u);
        s->cyc += 20u;
    }
    s->cyc += 8u + 10u; /* SUBI.B #$B4,D7; BRA.W */
    return true;
}

/* $04262E */
void snd_dac_channel(snd_t *s, uint32_t block, uint32_t d7, uint32_t a3, uint32_t a4) {
    snd_ch_t ch = { .s = s, .a6 = block, .a0 = s->cpu->a[0], .d7 = d7, .a3 = a3, .a4 = a4,
                    .sp = s->sp - 4u, .gone = false };
    snd_ch_t *c = &ch;
    const uint32_t a6 = block;
    snd_w8(s, SND_BASE + 0x12u, (uint8_t)d7);
    s->cyc += 12u + 16u;
    if ((snd_r8(s, a6) & 0x10u) != 0u) {
        s->cyc += 8u;
        snd_ch_resume(c, 0x0004263Au, c->sp, 0u); /* the channel off: never ran */
        return;
    }
    s->cyc += 10u + 10u; /* BEQ, BTST #2,D7 */
    if ((d7 & 0x04u) != 0u) {
        c->d7 = nat_with_b(c->d7, (uint8_t)(d7 - 4u));
        s->cyc += 8u + 4u;
    } else {
        s->cyc += 10u;
    }
    const uint8_t gate = (uint8_t)(snd_r8(s, a6 + 0x07u) - 1u);
    snd_w8(s, a6 + 0x07u, gate);
    s->cyc += 16u + (gate != 0u ? 10u : 12u);
    if (SND_FORCE) {
        snd_ch_resume(c, 0x0004264Cu, c->sp, 0u);
        return;
    }
    const uint8_t left = (uint8_t)(snd_r8(s, a6 + 0x06u) - 1u);
    snd_w8(s, a6 + 0x06u, left);
    s->cyc += 16u;
    if (left != 0u) {
        s->cyc += 10u;
    } else {
        snd_w8(s, a6, (uint8_t)(snd_r8(s, a6) & 0xF0u));
        s->cyc += 8u + 20u;
        if (!dac_read_sequence(c)) return;
    }
    if (!dac_fade(c)) return;
    /* $042760: the panning (its BRA.W returns to the NOP), then the sample request */
    const uint8_t f0 = snd_r8(s, a6 + 0x01u);
    snd_w8(s, a6 + 0x01u, (uint8_t)(f0 & ~0x04u));
    s->cyc += 20u;
    if ((f0 & 0x04u) != 0u) {
        s->cyc += 10u;
        if (!dac_pan(c, (uint8_t)c->d7)) return;
    } else {
        s->cyc += 8u;
    }
    s->cyc += 4u + 20u; /* NOP, BCLR #5,1(A6) */
    const uint8_t f1 = snd_r8(s, a6 + 0x01u);
    snd_w8(s, a6 + 0x01u, (uint8_t)(f1 & ~0x20u));
    bool request = false;
    if ((f1 & 0x20u) == 0u) {
        s->cyc += 10u;
    } else {
        s->cyc += 8u + 16u;
        if ((f1 & 0x40u) != 0u) {
            s->cyc += 10u;
        } else {
            s->cyc += 8u + 16u;
            if ((snd_r8(s, a6) & 0x02u) != 0u) {
                s->cyc += 10u;
            } else {
                s->cyc += 8u + 16u;
                bool faded = false;
                if ((f1 & 0x08u) != 0u) {
                    s->cyc += 8u + 16u;
                    faded = snd_r8(s, a6 + 0x70u) >= 0x20u;
                    s->cyc += faded ? 10u : 8u;
                } else {
                    s->cyc += 10u;
                }
                if (!faded) {
                    s->cyc += 12u;
                    if (snd_r8(s, a6 + 0x19u) != 0u) {
                        s->cyc += 10u;
                    } else {
                        s->cyc += 8u;
                        request = true;
                    }
                }
            }
        }
    }
    if (request) {
        const uint8_t number = (uint8_t)(snd_r8(s, a6 + 0x14u) + 0x80u);
        s->cyc += 12u + 8u;
        bus_hold(s);
        snd_dev_w8(s, Z80_REQUEST, number);
        s->cyc += 16u;
        snd_dev_w16(s, SND_BUSREQ, 0x0000u);
        s->cyc += 20u;
    }
    s->cyc += 12u + 16u; /* MOVE.B $12(A5),D7; RTS */
}
