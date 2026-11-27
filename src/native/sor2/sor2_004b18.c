/*
 * $004B18: look for one of the six objects at $FFF700 that the object in
 * A2 touches (EXP-0045). Returns with C clear when there is none (as on
 * every call on the route).
 *
 * Input: A2 an object below $FFFFF700 (an object at or above it takes a
 * path that never ran on the route: the routine then runs on the
 * interpreter from its entry, before anything changes).
 *
 * For each object b at $FFF700 ($80 apart), unless bit 7 of A2's +$48 is
 * set: when bit 6 of b's +$32 and bit 7 of b's +$49 are set, the depth
 * test $0053EA (native, called as C) compares the two. If they overlap in
 * depth (C set; never on the route), the original goes on at $004B54 with
 * a further test; that and the rest of the routine run on the interpreter
 * (nat_call), the stack then holding nothing of the routine.
 *
 * Registers left as the original leaves them: D6.W = $FFFF, A3 =
 * $FFFFFA00, and D0-D3 as the last depth test left them.
 *
 * Condition codes: C clear (ANDI #$FE,CCR); the others as the last BTST
 * and depth test left them, from MOVE.W #5,D6 before the first.
 *
 * Cycles: the original's instruction times summed per path.
 */
#include "../native.h"
#include "sor2.h"

enum {
    ENTRY = 0x00004B18u,
    TOUCHING = 0x00004B54u, /* after a depth overlap: never ran on the route */
    OTHERS = 0xFFFFF700u,
};

/* BTST: Z set when the bit is clear; the other flags are kept. */
static inline unsigned btst(unsigned ccr, uint8_t value, uint8_t bit) {
    return (ccr & ~NAT_Z) | ((value & bit) == 0u ? NAT_Z : 0u);
}

uint32_t sor2_004b18_find_touching(m68k_t *cpu) {
    const uint32_t self = cpu->a[2];
    if (self >= OTHERS) {
        const uint32_t cycles = nat_call(cpu, ENTRY);
        return cpu->faulted ? 0u : cycles - 16u; /* the hook charges the RTS */
    }
    uint32_t cycles = 14u + 10u + 8u + 8u + 4u + 20u; /* CMPA, BCS, MOVE, LEA; DBF exit, ANDI */
    unsigned ccr = nat_ccr(cpu) & NAT_X;              /* MOVE.W #5,D6 */
    const bool self_skips = (nat_r8(cpu, self + 0x48u) & 0x80u) != 0u;
    uint32_t other = OTHERS;
    for (uint16_t count = 5u;; count--) {
        ccr = btst(ccr, self_skips ? 0x80u : 0u, 0x80u);
        cycles += 16u + 8u + 10u; /* BTST; LEA, DBF */
        if (self_skips) {
            cycles += 10u;
        } else {
            cycles += 12u + 16u;
            ccr = btst(ccr, nat_r8(cpu, other + 0x32u), 0x40u);
            if ((ccr & NAT_Z) != 0u) {
                cycles += 10u;
            } else {
                cycles += 12u + 16u;
                ccr = btst(ccr, nat_r8(cpu, other + 0x49u), 0x80u);
                if ((ccr & NAT_Z) != 0u) {
                    cycles += 10u;
                } else {
                    cycles += 12u + 18u + 16u; /* BSR, RTS */
                    cpu->a[3] = other;
                    nat_set_ccr(cpu, ccr);
                    cycles += sor2_0053ea_depth_overlap(cpu);
                    ccr = nat_ccr(cpu);
                    if (SOR2_FORCE || (ccr & NAT_C) != 0u) {
                        /* BCC not taken (12), and from $004B54 on as the original */
                        cpu->d[6] = nat_with_w(cpu->d[6], count);
                        const uint32_t from = (ccr & NAT_C) != 0u ? TOUCHING : 0x00004B84u;
                        const uint32_t rest = nat_call(cpu, from);
                        if (cpu->faulted) return 0u;
                        /* Not yet spent: this pass's LEA and DBF and the exit's 4 + 20. */
                        cycles -= 8u + 10u + 4u + 20u;
                        return cycles + ((ccr & NAT_C) != 0u ? 12u : 10u) + rest - 16u;
                    }
                    cycles += 10u;
                }
            }
        }
        other += 0x80u;
        if (count == 0u) break;
    }
    cpu->a[3] = other;
    cpu->d[6] = nat_with_w(cpu->d[6], 0xFFFFu);
    nat_set_ccr(cpu, ccr & ~NAT_C);
    return cycles;
}
