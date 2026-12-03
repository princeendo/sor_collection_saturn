/*
 * The sound driver's shared channel routines (EXP-0049): the pitch
 * modulation step and the sequence commands that several channel types'
 * command tables share. Each function is the original from its entry to its
 * RTS, that included, and adds its instruction times to the channel's
 * pending time. Registers other than A0, D7 (snd_ch_t) and D0 are not
 * kept: no channel routine reads a scratch register a callee leaves
 * (EXP-0049). D0 is left in the CPU as the original leaves it, because the
 * FM channel routine can read the D0 an earlier one left (stage D).
 *
 * Channel block fields used here (A6):
 *   +$00 byte  bit 6: pitch modulation on
 *   +$27 byte  loop depth; +$28 bytes: loop counters; +$30 longs: loop
 *              starts; +$50 longs: loop exits (4 levels as used)
 *   +$7C word  modulation offset added to the pitch; +$7E/$7F bytes delay
 *              and step period; +$80 word step count, +$82 word step;
 *              +$84/$85/$86/$88 their running copies
 */
#include "../native.h"
#include "sor2_snd.h"

/* D0 as the original leaves it: its low byte, its low word, or all of it. */
static inline void d0_b(snd_t *s, uint8_t v) { s->cpu->d[0] = nat_with_b(s->cpu->d[0], v); }
static inline void d0_w(snd_t *s, uint16_t v) { s->cpu->d[0] = nat_with_w(s->cpu->d[0], v); }
static inline void d0_l(snd_t *s, uint32_t v) { s->cpu->d[0] = v; }

/* MULS #imm / MULU time: 38 + 2 per 1 bit (MULU) or per 01/10 pair (MULS). */
static uint32_t mul_time(uint16_t src, bool is_signed) {
    uint32_t v = is_signed ? ((((uint32_t)src << 1) ^ src) & 0xFFFFu) : src;
    uint32_t n = 0u;
    while (v != 0u) {
        v &= v - 1u;
        n++;
    }
    return 38u + 2u * n;
}

/* $040DE4: restart the modulation from its parameters. */
void snd_mod_reset(snd_ch_t *c) {
    snd_t *s = c->s;
    const uint32_t a6 = c->a6;
    snd_w8(s, a6 + 0x84u, snd_r8(s, a6 + 0x7Eu));
    snd_w8(s, a6 + 0x85u, snd_r8(s, a6 + 0x7Fu));
    snd_w16(s, a6 + 0x86u, snd_r16(s, a6 + 0x82u));
    snd_w16(s, a6 + 0x88u, (uint16_t)(snd_r16(s, a6 + 0x80u) >> 1));
    snd_w16(s, a6 + 0x7Cu, 0u);
    s->cyc += 20u + 20u + 20u + 12u + 8u + 12u + 16u + 16u;
}

/*
 * $040E08: one modulation step when bit 6 of +$00 is set: wait out the
 * delay +$84, then every +$7F frames add the step +$86 to the offset +$7C,
 * reversing the step every +$80 steps.
 */
void snd_mod_step(snd_ch_t *c) {
    snd_t *s = c->s;
    const uint32_t a6 = c->a6;
    s->cyc += 16u; /* BTST #6,(A6) */
    if ((snd_r8(s, a6) & 0x40u) == 0u) {
        s->cyc += 10u + 16u;
        return;
    }
    s->cyc += 8u + 12u; /* BEQ, TST.B $84 */
    const uint8_t delay = snd_r8(s, a6 + 0x84u);
    if (delay != 0u) {
        snd_w8(s, a6 + 0x84u, (uint8_t)(delay - 1u));
        s->cyc += 8u + 16u + 10u + 16u;
        return;
    }
    s->cyc += 10u + 16u; /* BEQ, SUBQ.B #1,$85 */
    const uint8_t period = (uint8_t)(snd_r8(s, a6 + 0x85u) - 1u);
    snd_w8(s, a6 + 0x85u, period);
    if (period != 0u) {
        s->cyc += 10u + 16u;
        return;
    }
    snd_w8(s, a6 + 0x85u, snd_r8(s, a6 + 0x7Fu));
    s->cyc += 8u + 20u + 12u; /* BNE, MOVE.B, TST.W $88 */
    if (snd_r16(s, a6 + 0x88u) != 0u) {
        s->cyc += 10u;
    } else {
        snd_w16(s, a6 + 0x86u, (uint16_t)(0u - snd_r16(s, a6 + 0x86u)));
        snd_w16(s, a6 + 0x88u, snd_r16(s, a6 + 0x80u));
        s->cyc += 8u + 16u + 20u;
    }
    snd_w16(s, a6 + 0x88u, (uint16_t)(snd_r16(s, a6 + 0x88u) - 1u));
    const uint16_t step = snd_r16(s, a6 + 0x86u);
    snd_w16(s, a6 + 0x7Cu, (uint16_t)(snd_r16(s, a6 + 0x7Cu) + step));
    d0_w(s, step); /* MOVE.W $86(A6),D0 */
    s->cyc += 16u + 12u + 16u + 16u;
}

/* $041BF4 (FM, samples): the instrument +$14 from the next byte; bit 0 of +$01 set. */
void snd_cmd_instrument(snd_ch_t *c) {
    snd_t *s = c->s;
    const uint8_t v = nat_r8(s->cpu, c->a0);
    snd_w8(s, c->a6 + 0x14u, v);
    d0_b(s, v);
    c->a0 += 1u;
    snd_w8(s, c->a6 + 0x01u, (uint8_t)(snd_r8(s, c->a6 + 0x01u) | 0x01u));
    s->cyc += 8u + 12u + 20u + 16u;
}

/* $041C28: the attenuation +$15 from the table at $04291A by the volume; bit 1 of +$01 set. */
static void fm_attenuation(snd_ch_t *c, uint8_t volume) {
    snd_t *s = c->s;
    const uint8_t att = nat_r8(s->cpu, 0x0004291Au + volume);
    snd_w8(s, c->a6 + 0x15u, att);
    d0_l(s, att); /* D0 was cleared (MOVEQ #0) by both callers */
    snd_w8(s, c->a6 + 0x01u, (uint8_t)(snd_r8(s, c->a6 + 0x01u) | 0x02u));
    s->cyc += 8u + 14u + 12u + 20u + 16u;
}

/*
 * $041C02 (FM, samples): the volume +$16 from the next byte, less 2 on a
 * music channel, plus +$78 on an effect channel, at most $13; then the
 * attenuation. (The clamp to 0 after TST.B/BCC cannot run: TST clears C.)
 */
void snd_cmd_fm_volume(snd_ch_t *c) {
    snd_t *s = c->s;
    uint8_t v = nat_r8(s->cpu, c->a0);
    c->a0 += 1u;
    s->cyc += 4u + 8u + 10u;
    if ((c->d7 & 0x80000000u) != 0u) {
        v = (uint8_t)(v + snd_r8(s, c->a6 + 0x78u));
        s->cyc += 8u + 12u + 10u;
    } else {
        v = (uint8_t)(v - 2u);
        s->cyc += 10u + 4u;
    }
    s->cyc += 4u + 10u + 8u;
    if (v <= 0x13u) {
        s->cyc += 10u;
    } else {
        v = 0x13u;
        s->cyc += 8u + 4u;
    }
    snd_w8(s, c->a6 + 0x16u, v);
    s->cyc += 12u;
    fm_attenuation(c, v);
}

/* $041DC0 (FM, samples): the volume +$16 changed by a signed byte; the clamps never ran. */
bool snd_cmd_fm_volume_add_peek(const snd_ch_t *c) {
    const uint8_t v = (uint8_t)(snd_r8(c->s, c->a6 + 0x16u) + nat_r8(c->s->cpu, c->a0));
    return (v & 0x80u) != 0u || v > 0x13u;
}
void snd_cmd_fm_volume_add(snd_ch_t *c) {
    snd_t *s = c->s;
    const uint8_t v = (uint8_t)(snd_r8(s, c->a6 + 0x16u) + nat_r8(s->cpu, c->a0));
    c->a0 += 1u;
    snd_w8(s, c->a6 + 0x16u, v);
    s->cyc += 4u + 8u + 16u + 10u + 16u + 10u + 12u + 10u;
    fm_attenuation(c, v);
}

/* $041C66 (FM, samples): the panning +$17 from the next byte; bit 2 of +$01 set. */
void snd_cmd_pan(snd_ch_t *c) {
    snd_t *s = c->s;
    const uint8_t v = nat_r8(s->cpu, c->a0);
    snd_w8(s, c->a6 + 0x17u, v);
    d0_b(s, v);
    c->a0 += 1u;
    snd_w8(s, c->a6 + 0x01u, (uint8_t)(snd_r8(s, c->a6 + 0x01u) | 0x04u));
    s->cyc += 8u + 12u + 20u + 16u;
}

/* $041C5E: +$18 = the next byte (the gate: frames cut from each note). */
void snd_cmd_set_gate(snd_ch_t *c) {
    const uint8_t v = nat_r8(c->s->cpu, c->a0);
    snd_w8(c->s, c->a6 + 0x18u, v);
    d0_b(c->s, v);
    c->a0 += 1u;
    c->s->cyc += 8u + 12u + 16u;
}

/* $041DEC: open a loop level: its counter cleared, its start = A0 + 2. */
void snd_cmd_loop_start(snd_ch_t *c) {
    snd_t *s = c->s;
    const uint32_t a6 = c->a6;
    c->a0 += 2u;
    const uint8_t level = snd_r8(s, a6 + 0x27u);
    snd_w8(s, a6 + 0x28u + level, 0u);
    snd_w32(s, a6 + 0x30u + 4u * level, c->a0);
    snd_w8(s, a6 + 0x27u, (uint8_t)(level + 1u));
    d0_l(s, 4u * level);
    s->cyc += 8u + 4u + 12u + 8u + 8u + 18u + 10u + 18u + 16u + 16u;
}

/*
 * $041E0C: close the loop level: the first time, set its counter from the
 * operand byte and remember where the loop exits (A0 + 4, the operands'
 * end); then count down: back to the start while it runs, else past the
 * operands and one level up. The original saves A2 on the stack around the
 * exit store: that long is written below `sp` as it does.
 */
void snd_cmd_loop_end(snd_ch_t *c, uint32_t sp) {
    snd_t *s = c->s;
    const uint32_t a6 = c->a6;
    const uint8_t level = (uint8_t)(snd_r8(s, a6 + 0x27u) - 1u);
    const uint32_t counter = a6 + 0x28u + level;
    d0_l(s, level);
    s->cyc += 4u + 12u + 4u + 8u + 8u + 4u + 10u + 14u;
    if (snd_r8(s, counter) != 0u) {
        s->cyc += 10u;
    } else {
        const uint8_t count = nat_r8(s->cpu, c->a0 + 1u);
        snd_w8(s, counter, count);
        snd_w32(s, sp - 4u, a6 + 0x30u); /* MOVE.L A2,-(A7) */
        snd_w32(s, a6 + 0x50u + 4u * level, c->a0 + 4u);
        s->cyc += 8u + 8u + 18u + 8u + 12u + 8u + 18u + 12u + 8u;
    }
    const uint8_t left = (uint8_t)(snd_r8(s, counter) - 1u);
    snd_w8(s, counter, left);
    s->cyc += 18u;
    if (left == 0u) {
        c->a0 += 4u;
        snd_w8(s, a6 + 0x27u, level);
        s->cyc += 10u + 8u + 16u + 16u;
    } else {
        c->a0 = snd_r32(s, a6 + 0x30u + 4u * level);
        s->cyc += 8u + 18u + 10u + 16u;
    }
}

/* $041E50: leave the loop level early on its last pass (counter 1). */
void snd_cmd_loop_exit(snd_ch_t *c) {
    snd_t *s = c->s;
    const uint32_t a6 = c->a6;
    c->a0 += 2u;
    const uint8_t level = (uint8_t)(snd_r8(s, a6 + 0x27u) - 1u);
    d0_l(s, level);
    s->cyc += 8u + 4u + 12u + 4u + 8u + 8u + 4u + 10u + 18u;
    if (snd_r8(s, a6 + 0x28u + level) != 1u) {
        s->cyc += 10u + 16u;
        return;
    }
    c->a0 = snd_r32(s, a6 + 0x50u + 4u * level);
    snd_w8(s, a6 + 0x27u, level);
    s->cyc += 8u + 18u + 16u + 16u;
}

/* The word at A0 (low byte first) for $041ED8; A0 += 2. */
static uint16_t le_word(snd_ch_t *c) {
    const uint16_t v = (uint16_t)(nat_r8(c->s->cpu, c->a0) | (nat_r8(c->s->cpu, c->a0 + 1u) << 8));
    c->a0 += 2u;
    return v;
}

/* $041EB6, $041EC2: the delay or the period from the next byte. */
static void mod_delay(snd_ch_t *c, uint32_t field) {
    const uint8_t v = nat_r8(c->s->cpu, c->a0);
    c->a0 += 1u;
    d0_b(c->s, v);
    snd_w8(c->s, c->a6 + field, v);
    snd_w8(c->s, c->a6 + field + 6u, v);
    c->s->cyc += 8u + 12u + 12u + 16u;
}

/* $041ED8 with $041F00: the step from the next word, scaled for PSG channels. */
static void mod_step_size(snd_ch_t *c) {
    snd_t *s = c->s;
    uint16_t step = le_word(c);
    s->cyc += 4u + 12u + 22u + 8u + 8u + 18u + 8u; /* ..., BSR, CMPI.B #$80,D7 */
    if ((uint8_t)c->d7 < 0x80u) {
        s->cyc += 10u + 16u;
    } else {
        const int32_t scaled = (int32_t)(int16_t)step * 0x10A;
        step = (uint16_t)(scaled >> 8);
        s->cyc += 8u + mul_time(0x010Au, true) + 4u + 24u + 16u;
    }
    snd_w16(s, c->a6 + 0x82u, step);
    snd_w16(s, c->a6 + 0x86u, step);
    s->cyc += 12u + 12u + 16u;
}

/* $041EF0: the step count from the next byte. */
static void mod_steps(snd_ch_t *c) {
    const uint8_t v = nat_r8(c->s->cpu, c->a0);
    c->a0 += 1u;
    d0_l(c->s, (uint32_t)(v >> 1));
    snd_w16(c->s, c->a6 + 0x80u, v);
    snd_w16(c->s, c->a6 + 0x88u, (uint16_t)(v >> 1));
    c->s->cyc += 4u + 8u + 12u + 8u + 12u + 16u;
}

/* $041E78: modulation sub-commands; the ones that ran: 0, 1, 3, 4, 6. */
bool snd_cmd_modulation_peek(const snd_ch_t *c) {
    const uint8_t sub = nat_r8(c->s->cpu, c->a0);
    return !(sub == 0u || sub == 1u || sub == 3u || sub == 4u || sub == 6u);
}

void snd_cmd_modulation(snd_ch_t *c) {
    snd_t *s = c->s;
    const uint8_t sub = nat_r8(s->cpu, c->a0);
    c->a0 += 1u;
    d0_l(s, nat_r16(s->cpu, 0x00041E88u + 2u * sub)); /* the table word */
    s->cyc += 4u + 8u + 4u + 14u + 22u; /* ..., JSR (PC,D0.W) */
    switch (sub) {
    case 0u: /* $041E96: all four parameters, modulation on */
        s->cyc += 18u;
        mod_delay(c, 0x7Eu);
        s->cyc += 18u;
        mod_delay(c, 0x7Fu);
        s->cyc += 18u;
        mod_step_size(c);
        s->cyc += 18u;
        mod_steps(c);
        snd_w8(s, c->a6, (uint8_t)(snd_r8(s, c->a6) | 0x40u));
        s->cyc += 20u + 16u;
        break;
    case 1u: /* $041EA6: modulation off */
        snd_w8(s, c->a6, (uint8_t)(snd_r8(s, c->a6) & ~0x40u));
        s->cyc += 20u + 16u;
        break;
    case 3u:
        mod_delay(c, 0x7Eu);
        break;
    case 4u:
        mod_delay(c, 0x7Fu);
        break;
    default: /* 6 */
        mod_steps(c);
        break;
    }
    s->cyc += 16u; /* RTS */
}

/*
 * $041B94: extended commands $FF xx through the table at $041BA8. Ran:
 * xx = $F3 ($041BB4: +$73 from the next byte, bit 5 of +$74 set) and
 * xx = $F5 with a zero operand ($041BC2: bit 5 of +$74 cleared, bit 1 of
 * +$01 set).
 */
bool snd_cmd_extended_peek(const snd_ch_t *c) {
    const uint8_t sub = nat_r8(c->s->cpu, c->a0);
    if (sub == 0xF3u) return false;
    return !(sub == 0xF5u && nat_r8(c->s->cpu, c->a0 + 1u) == 0u);
}

void snd_cmd_extended(snd_ch_t *c) {
    snd_t *s = c->s;
    const uint32_t a6 = c->a6;
    const uint8_t sub = nat_r8(s->cpu, c->a0);
    const uint8_t arg = nat_r8(s->cpu, c->a0 + 1u);
    c->a0 += 2u;
    d0_b(s, arg);
    s->cyc += 4u + 8u + 8u + 4u + 14u + 22u + 8u; /* ..., JSR, MOVE.B (A0)+,D0 */
    if (sub == 0xF3u) {
        snd_w8(s, a6 + 0x73u, arg);
        snd_w8(s, a6 + 0x74u, (uint8_t)(snd_r8(s, a6 + 0x74u) | 0x20u));
        s->cyc += 12u + 20u + 16u;
    } else {
        snd_w8(s, a6 + 0x74u, (uint8_t)(snd_r8(s, a6 + 0x74u) & ~0x20u));
        snd_w8(s, a6 + 0x01u, (uint8_t)(snd_r8(s, a6 + 0x01u) | 0x02u));
        s->cyc += 8u + 20u + 20u + 16u;
    }
    s->cyc += 16u; /* RTS */
}
