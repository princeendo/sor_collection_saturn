/*
 * $00F496: the direction (0-7) from an enemy to its target (task 10,
 * EXP-0050 batch 4). Called from enemy handlers ($013E96, $013EA8,
 * $013EBA, $0166A2, $0166B4).
 *
 * Saves D1-D3/A0 (MOVEM.L), calls $00F234 (native, as C) to pick the
 * target, and turns its D1 (bit 0 not to the left, bit 1 not above), D2
 * (|dX|) and D3 (|dY|) into D0: with |dY| above 2, |dX| above $10 is a
 * diagonal (3 or 5 down, 1 or 7 up, by bit 0), else 4 (down) or 0 (up);
 * with |dY| at most 2, 2 or 6 by bit 0. With no player in play (carry from
 * $00F234; never on the route) D0 = 4. Then carry is cleared and D1-D3/A0
 * restored.
 *
 * Stack: D1, D2, D3, A0 at A7 - 20 .. A7 - 8 (the hook's A7) as the
 * original's MOVEM leaves them; $00F234 runs below them.
 *
 * Registers left as the original leaves them: D0 the direction (a long),
 * D1-D3/A0 as on entry, the rest as $00F234 leaves them (it restores
 * D4-D7/A1).
 *
 * Condition codes: N Z of D0 (MOVEQ), V C clear, X from $00F234.
 *
 * Cycles: the original's per path, $00F234 included.
 */
#include "../native.h"
#include "sor2.h"

uint32_t sor2_00f496_direction8(m68k_t *cpu) {
    const uint32_t sp = cpu->a[7];
    const uint32_t frame = sp - 4u - 16u; /* the original's A7 after MOVEM.L D1-D3/A0,-(A7) */
    nat_w32(cpu, frame + 0u, cpu->d[1]);
    nat_w32(cpu, frame + 4u, cpu->d[2]);
    nat_w32(cpu, frame + 8u, cpu->d[3]);
    nat_w32(cpu, frame + 12u, cpu->a[0]);
    cpu->a[7] = frame;
    nat_spend(cpu, 40u + 18u); /* MOVEM.L, BSR; in case $00F234 hands back */
    uint32_t cycles = sor2_00f234_pick_target(cpu) + 16u;
    if (cpu->faulted) return 0u;
    const unsigned x = nat_ccr(cpu) & NAT_X;
    uint32_t code;
    if ((nat_ccr(cpu) & NAT_C) != 0u) {
        code = 4u;
        cycles += 8u + 4u + 10u; /* BCC not taken, MOVEQ, BRA.W */
    } else {
        const uint16_t bits = nat_dw(cpu, 1u);
        const uint16_t dx = nat_dw(cpu, 2u);
        const uint16_t dy = nat_dw(cpu, 3u);
        const bool right = (bits & 1u) != 0u;
        cycles += 10u + 8u; /* BCC, CMPI.W #2,D3 */
        if (dy <= 2u) {
            cycles += 10u + 10u; /* BLS.W, BTST #0 */
            code = right ? 2u : 6u;
            cycles += right ? 12u + 10u : 10u;
        } else {
            cycles += 12u + 10u + 12u + 8u; /* BLS.W, BTST #1, BEQ.W, CMPI.W #$10,D2 */
            const bool down = (bits & 2u) != 0u;
            if (!down) cycles -= 2u; /* BEQ.W taken: 10 */
            if (dx <= 0x10u) {
                code = down ? 4u : 0u;
                cycles += 10u;
            } else {
                cycles += 12u + 10u; /* BLS.W, BTST #0 */
                if (down) code = right ? 3u : 5u;
                else code = right ? 1u : 7u;
                cycles += right ? 12u + 10u : 10u;
            }
        }
        cycles += code == 7u ? 4u : 4u + 10u; /* MOVEQ, BRA.W ($00F514 falls through) */
    }
    cpu->d[0] = code;
    cpu->d[1] = nat_r32(cpu, frame + 0u);
    cpu->d[2] = nat_r32(cpu, frame + 4u);
    cpu->d[3] = nat_r32(cpu, frame + 8u);
    cpu->a[0] = nat_r32(cpu, frame + 12u);
    cpu->a[7] = sp;
    nat_set_ccr(cpu, x | nat_ccr_nz32(code));
    return cycles + 20u + 44u; /* ANDI #$FE,CCR, MOVEM.L */
}
