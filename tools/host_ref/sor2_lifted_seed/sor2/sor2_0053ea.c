/*
 * $0053EA: do two objects overlap in depth? (EXP-0045)
 *
 * Input: A2 and A3 two objects; +$24 word their depth (Y) position, +$6A
 * word their half depth. With a = A2 and b = A3, computes
 *   d = (a.y + a.half) - (b.y - b.half)
 * and returns C set when 0 <= d <= 2 * (a.half + b.half), that is when the
 * two depth ranges overlap; C clear otherwise. Called by $004B18 and four
 * other routines.
 *
 * Registers left as the original leaves them (word operations, low words
 * only): D1.W = d, D0.W = b.y - b.half, D3.W = a.half and D2.W = b.half,
 * both doubled and D2.W summed (2 * (a.half + b.half)) unless d < 0.
 *
 * Condition codes: d < 0: from SUB.W (X N Z V C), C then cleared.
 * Otherwise X from the last ADD.W, N Z V from CMP.W D2,D1, and C set
 * (ORI #1,CCR) when d <= D2.W as a signed compare, else cleared.
 *
 * Cycles: the original's instruction times per path (90, 116 or 118).
 */
#include "../native.h"
#include "sor2.h"

uint32_t sor2_0053ea_depth_overlap(m68k_t *cpu) {
    const uint32_t a = cpu->a[2];
    const uint32_t b = cpu->a[3];
    const uint16_t a_half = nat_r16(cpu, a + 0x6Au);
    const uint16_t sum = (uint16_t)(a_half + nat_r16(cpu, a + 0x24u));
    const uint16_t b_half = nat_r16(cpu, b + 0x6Au);
    const uint16_t b_low = (uint16_t)(nat_r16(cpu, b + 0x24u) - b_half);
    const uint16_t d = (uint16_t)(sum - b_low);
    cpu->d[0] = nat_with_w(cpu->d[0], b_low);
    cpu->d[1] = nat_with_w(cpu->d[1], d);
    if ((d & 0x8000u) != 0u) { /* BMI */
        cpu->d[2] = nat_with_w(cpu->d[2], b_half);
        cpu->d[3] = nat_with_w(cpu->d[3], a_half);
        nat_set_ccr(cpu, nat_ccr_sub16(sum, b_low) & ~NAT_C);
        return 12u + 4u + 12u + 12u + 12u + 4u + 4u + 10u + 20u;
    }
    const uint16_t a2 = (uint16_t)(a_half * 2u);
    const uint16_t b2 = (uint16_t)(b_half * 2u);
    const uint16_t limit = (uint16_t)(b2 + a2);
    cpu->d[2] = nat_with_w(cpu->d[2], limit);
    cpu->d[3] = nat_with_w(cpu->d[3], a2);
    const unsigned x = nat_ccr_add16(b2, a2) & NAT_X;
    const unsigned cmp = nat_ccr_cmp16(d, limit) & (NAT_N | NAT_Z | NAT_V);
    const uint32_t cycles = 12u + 4u + 12u + 12u + 12u + 4u + 4u + 12u + 4u + 4u + 4u + 4u;
    if ((int16_t)d > (int16_t)limit) { /* BGT: apart */
        nat_set_ccr(cpu, x | cmp);
        return cycles + 10u + 20u;
    }
    nat_set_ccr(cpu, x | cmp | NAT_C);
    return cycles + 8u + 20u;
}
