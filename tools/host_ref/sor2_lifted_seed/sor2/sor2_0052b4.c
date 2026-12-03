/*
 * $0052B4: look for a large object that the object in A2 can grab (task
 * 10, EXP-0050 batch 4). Called from $00C07E (the player's handler).
 *
 * Input: A2 the grabbing object. For each of the eight objects at $FFEF00
 * ($100 apart, A3) other than A2: it must have +$50 zero, bit 7 of +$49
 * set, bits 4 and 5 of +$49 clear and +$5E zero, overlap A2 in depth
 * ($0053EA, native, called as C), and lie in front of A2 in X:
 * 0 <= A2.x - (A3.x - A3.+$66) < 2 * A3.+$66. The first one found is
 * grabbed: bit 0 of its +$49 cleared (set again when bit 0 of A2's +$0F
 * is clear), bit 5 of A2's +$49 and bit 4 of its +$49 set, A2's +$86 = A3
 * and its +$8A = A2, the other two links cleared; the routine returns at
 * once with A3 the object.
 *
 * Registers left as the original leaves them: D6.W the count left ($FFFF
 * when none was found), A3 the object found (else $FFFFF700), D0-D3 as
 * $0053EA and the X test leave them.
 *
 * Condition codes: none found: from the last test that skipped an object
 * (CMPA.L, TST.W, BTST, $0053EA's C, SUB.W, CMP.W); found: CLR.L (Z set,
 * N V C clear), X from ADD.W D2,D2.
 *
 * Cycles: the original's per path, $0053EA included.
 */
#include "../native.h"
#include "sor2.h"

enum {
    GROUP = 0xFFFFEF00u,
    STRIDE = 0x100u,
};

/* BTST: Z the complement of the bit, the rest unchanged. */
static unsigned ccr_btst(unsigned ccr, uint8_t v, unsigned bit) {
    return (ccr & ~NAT_Z) | (((v >> bit) & 1u) == 0u ? NAT_Z : 0u);
}

uint32_t sor2_0052b4_find_grab(m68k_t *cpu) {
    const uint32_t self = cpu->a[2];
    unsigned ccr = (nat_ccr(cpu) & NAT_X) | nat_ccr_nz16(7u); /* MOVE.W #7,D6 */
    uint16_t left = 7u;
    uint32_t other = GROUP;
    uint32_t cycles = 8u + 8u; /* MOVE.W, LEA */
    for (;;) {
        cpu->a[3] = other;
        ccr = (ccr & NAT_X) | nat_ccr_cmp32(other, self);
        cycles += 6u; /* CMPA.L */
        bool found = false;
        if (other == self) {
            cycles += 10u;
        } else {
            const uint16_t busy = nat_r16(cpu, other + 0x50u);
            ccr = (ccr & NAT_X) | nat_ccr_nz16(busy);
            cycles += 12u + 12u;
            if (busy != 0u) {
                cycles += 10u;
                goto next;
            }
            const uint8_t flags = nat_r8(cpu, other + 0x49u);
            cycles += 12u + 16u;
            ccr = ccr_btst(ccr, flags, 7u);
            if ((flags & 0x80u) == 0u) {
                cycles += 10u;
                goto next;
            }
            cycles += 12u + 16u;
            ccr = ccr_btst(ccr, flags, 4u);
            if ((flags & 0x10u) != 0u) {
                cycles += 10u;
                goto next;
            }
            cycles += 12u + 16u;
            ccr = ccr_btst(ccr, flags, 5u);
            if ((flags & 0x20u) != 0u) {
                cycles += 10u;
                goto next;
            }
            const uint16_t marker = nat_r16(cpu, other + 0x5Eu);
            ccr = (ccr & NAT_X) | nat_ccr_nz16(marker);
            cycles += 12u + 12u;
            if (marker != 0u) {
                cycles += 10u;
                goto next;
            }
            cycles += 12u + 18u; /* BNE.W not taken, BSR */
            nat_set_ccr(cpu, ccr);
            cycles += sor2_0053ea_depth_overlap(cpu) + 16u;
            ccr = nat_ccr(cpu);
            if ((ccr & NAT_C) == 0u) {
                cycles += 10u; /* BCC.W */
                goto next;
            }
            const uint16_t self_x = nat_r16(cpu, self + 0x02u);
            const uint16_t half = nat_r16(cpu, other + 0x66u);
            const uint16_t other_x = nat_r16(cpu, other + 0x02u);
            const uint16_t edge = (uint16_t)(other_x - half);
            const uint16_t dx = (uint16_t)(self_x - edge);
            cpu->d[0] = nat_with_w(cpu->d[0], edge);
            cpu->d[1] = nat_with_w(cpu->d[1], dx);
            cpu->d[2] = nat_with_w(cpu->d[2], half);
            ccr = nat_ccr_sub16(self_x, edge);
            cycles += 12u + 12u + 12u + 12u + 4u + 4u; /* BCC.W, three MOVE.W, two SUB.W */
            if ((dx & 0x8000u) != 0u) {
                cycles += 10u; /* BMI.W */
                goto next;
            }
            const uint16_t width = (uint16_t)(half * 2u);
            cpu->d[2] = nat_with_w(cpu->d[2], width);
            ccr = (nat_ccr_add16(half, half) & NAT_X) | nat_ccr_cmp16(dx, width);
            cycles += 12u + 4u + 4u; /* BMI.W, ADD.W, CMP.W */
            if ((ccr & NAT_N) == 0u) {
                cycles += 10u; /* BPL.W */
                goto next;
            }
            cycles += 12u; /* BPL.W not taken */
            found = true;
        }
        if (found) {
            /* Grab it. */
            const uint8_t other_flags = nat_r8(cpu, other + 0x49u);
            nat_w8(cpu, other + 0x49u, (uint8_t)(other_flags & ~0x01u)); /* BCLR #0 */
            const uint8_t facing = nat_r8(cpu, self + 0x0Fu);
            cycles += 20u + 16u;
            if ((facing & 0x01u) != 0u) {
                cycles += 10u; /* BNE */
            } else {
                nat_w8(cpu, other + 0x49u, (uint8_t)(nat_r8(cpu, other + 0x49u) | 0x01u));
                cycles += 12u + 20u; /* BNE not taken, BSET #0 */
            }
            nat_w8(cpu, self + 0x49u, (uint8_t)(nat_r8(cpu, self + 0x49u) | 0x20u));
            nat_w8(cpu, other + 0x49u, (uint8_t)(nat_r8(cpu, other + 0x49u) | 0x10u));
            nat_w32(cpu, self + 0x86u, other);
            nat_w32(cpu, self + 0x8Au, 0u);
            nat_w32(cpu, other + 0x8Au, self);
            nat_w32(cpu, other + 0x86u, 0u);
            cpu->d[6] = nat_with_w(cpu->d[6], left);
            nat_set_ccr(cpu, (ccr & NAT_X) | NAT_Z); /* CLR.L */
            return cycles + 20u + 20u + 16u + 24u + 16u + 24u;
        }
    next:
        other += STRIDE;
        cycles += 8u; /* LEA */
        if (left == 0u) {
            cycles += 14u;
            break;
        }
        left--;
        cycles += 10u;
    }
    cpu->a[3] = other;
    cpu->d[6] = nat_with_w(cpu->d[6], 0xFFFFu);
    nat_set_ccr(cpu, ccr);
    return cycles;
}
