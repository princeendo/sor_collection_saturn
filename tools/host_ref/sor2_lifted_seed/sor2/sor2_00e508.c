/*
 * $00E508: count the objects in use among the six at $FFF100 ($100
 * apart): those whose word +$00 is nonzero (task 10, EXP-0050 batch 4).
 * Called from $00DEF8 (in $00DE6A) and $00E042.
 *
 * Registers left as the original leaves them: D0 = the count, D2 =
 * $0000FFFF, A1 = $FFFFF700.
 *
 * Condition codes: the last object in use: from ADDQ.W #1,D0 (X N Z V C);
 * else from its TST.W (Z set, N V C clear), X from the last ADDQ.W or as
 * on entry.
 *
 * Cycles: 16, then 42 per object (+6 for one in use), +4 for the last.
 */
#include "../native.h"
#include "sor2.h"

enum {
    GROUP = 0xFFFFF100u,
    STRIDE = 0x100u,
};

uint32_t sor2_00e508_count_group(m68k_t *cpu) {
    unsigned ccr = nat_ccr(cpu) & NAT_X;
    uint16_t count = 0u;
    uint32_t cycles = 8u + 4u + 4u; /* LEA, MOVEQ, MOVEQ */
    for (uint32_t obj = GROUP; obj < GROUP + 6u * STRIDE; obj += STRIDE) {
        const uint16_t state = nat_r16(cpu, obj);
        if (state == 0u) {
            ccr = (ccr & NAT_X) | NAT_Z; /* TST.W */
            cycles += 12u + 10u;
        } else {
            ccr = nat_ccr_add16(count, 1u);
            count++;
            cycles += 12u + 12u + 4u;
        }
        cycles += 16u + 10u; /* ADDA.L, DBF */
    }
    cpu->d[0] = count;
    cpu->d[2] = 0x0000FFFFu;
    cpu->a[1] = GROUP + 6u * STRIDE;
    nat_set_ccr(cpu, ccr);
    return cycles + 4u; /* the last DBF falls through: 14 */
}
