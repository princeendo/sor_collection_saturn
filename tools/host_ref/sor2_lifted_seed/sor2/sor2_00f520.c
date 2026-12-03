/*
 * $00F520: an enemy's step direction toward its target, from a table
 * (task 10, EXP-0050 batch 4). Called from enemy handlers ($013E74,
 * $01666E).
 *
 * Input: bit 0 of D0.B (a variant). Saves D1-D4/A0 (MOVEM.L), keeps
 * D0.B in D4, calls $00F234 (native, as C) and turns its D1 (bit 0 not
 * to the left, bit 1 not above), D2 (|dX|) and D3 (|dY|) into an even
 * index: with |dY| above 2, |dX| at most $10 gives 8 (down) or 0 (up),
 * else 6/$A (down) or 2/$E (up) by bit 0; with |dY| at most 2, 4 or $C by
 * bit 0; with no player in play (never on the route) 0. The index plus
 * the variant bit selects a byte of the table at $00F5A2, returned in D0.
 * Carry is cleared and D1-D4/A0 restored.
 *
 * Stack: D1, D2, D3, D4, A0 at A7 - 24 .. A7 - 8 (the hook's A7) as the
 * original's MOVEM leaves them; $00F234 runs below them.
 *
 * Registers left as the original leaves them: D0 the table byte (a long),
 * D1-D4/A0 as on entry, the rest as $00F234 leaves them.
 *
 * Condition codes: N Z of the byte, V C clear, X from ADD.W D4,D0 (clear).
 *
 * Cycles: the original's per path, $00F234 included.
 */
#include "../native.h"
#include "sor2.h"

enum {
    STEPS = 0x0000F5A2u, /* MOVE.B $C(PC,D0.W),D0 at $00F594 */
};

uint32_t sor2_00f520_step_direction(m68k_t *cpu) {
    const uint32_t sp = cpu->a[7];
    const uint32_t frame = sp - 4u - 20u; /* after MOVEM.L D1-D4/A0,-(A7) */
    nat_w32(cpu, frame + 0u, cpu->d[1]);
    nat_w32(cpu, frame + 4u, cpu->d[2]);
    nat_w32(cpu, frame + 8u, cpu->d[3]);
    nat_w32(cpu, frame + 12u, cpu->d[4]);
    nat_w32(cpu, frame + 16u, cpu->a[0]);
    cpu->d[4] = nat_with_b(cpu->d[4], (uint8_t)cpu->d[0]); /* MOVE.B D0,D4 */
    cpu->a[7] = frame;
    nat_spend(cpu, 48u + 4u + 18u); /* MOVEM.L, MOVE.B, BSR; in case $00F234 hands back */
    uint32_t cycles = sor2_00f234_pick_target(cpu) + 16u;
    if (cpu->faulted) return 0u;
    uint16_t index;
    if ((nat_ccr(cpu) & NAT_C) != 0u) {
        index = 0u;
        cycles += 10u; /* BCS */
    } else {
        const uint16_t bits = nat_dw(cpu, 1u);
        const uint16_t dx = nat_dw(cpu, 2u);
        const uint16_t dy = nat_dw(cpu, 3u);
        const bool right = (bits & 1u) != 0u;
        cycles += 8u + 8u; /* BCS, CMPI.W #2,D3 */
        if (dy <= 2u) {
            cycles += 10u + 10u; /* BLS.S, BTST #0 */
            index = right ? 4u : 0xCu;
            cycles += right ? 8u + 10u : 10u;
        } else {
            const bool down = (bits & 2u) != 0u;
            cycles += 8u + 10u + (down ? 8u : 10u) + 8u; /* BLS.S, BTST #1, BEQ.S, CMPI.W #$10,D2 */
            if (dx <= 0x10u) {
                index = down ? 8u : 0u;
                cycles += 10u;
            } else {
                cycles += 8u + 10u; /* BLS.S, BTST #0 */
                if (down) index = right ? 6u : 0xAu;
                else index = right ? 2u : 0xEu;
                cycles += right ? 8u + 10u : 10u;
            }
        }
    }
    cycles += index == 0xEu ? 4u : 4u + 10u; /* MOVEQ, BRA.S ($00F58C falls through) */
    const uint16_t variant = (uint16_t)(nat_dw(cpu, 4u) & 1u);
    const uint16_t at = (uint16_t)(index + variant);
    const uint8_t step = nat_r8(cpu, STEPS + nat_sx16(at));
    cpu->d[0] = step;
    cpu->d[1] = nat_r32(cpu, frame + 0u);
    cpu->d[2] = nat_r32(cpu, frame + 4u);
    cpu->d[3] = nat_r32(cpu, frame + 8u);
    cpu->d[4] = nat_r32(cpu, frame + 12u);
    cpu->a[0] = nat_r32(cpu, frame + 16u);
    cpu->a[7] = sp;
    nat_set_ccr(cpu, (nat_ccr_add16(index, variant) & NAT_X) | nat_ccr_nz8(step));
    /* ANDI.W #1,D4, ADD.W, MOVE.B, ANDI #$FE,CCR, MOVEM.L */
    return cycles + 8u + 4u + 14u + 20u + 52u;
}
