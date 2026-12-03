/*
 * $00F5B2: an enemy keeps a distance from its target that depends on its
 * slot (task 10, EXP-0050 batch 4). Called from enemy handlers ($013E26,
 * $013E84, $01660C, $01667E).
 *
 * Input: A2 the enemy (one of the six at $FFF100), D0.W a base distance.
 * Saves D1-D4/A0 (MOVEM.L); D4.W = (A2 - $FFF100) / 32 - $14 + D0.W, the
 * wanted distance; the speed +$D6 = the byte +$F3; then $00F234 (native,
 * as C) picks the target and gives the distance (D0.W, |dX| + |dY|) and D1
 * (bit 0: target not to the left). When the distance is within 3 of the
 * wanted one, +$D6 = 6. D0 = -1 at exactly the wanted distance, else 2
 * (moving away: bit 0 of D1 set when too close, clear when too far) or 6.
 * Carry is cleared and D1-D4/A0 restored. With no player in play (never
 * on the route) the registers are restored and carry stays set.
 *
 * Stack: D1, D2, D3, D4, A0 at A7 - 24 .. A7 - 8 (the hook's A7) as the
 * original's MOVEM leaves them; $00F234 runs below them.
 *
 * Registers left as the original leaves them: D0 as above (a long, or the
 * word $00F234 left with no player), D1-D4/A0 as on entry, the rest as
 * $00F234 leaves them.
 *
 * Condition codes: from the last MOVEQ/BTST/ADDQ.W with C cleared, X from
 * SUB.W or NEG.W; with no player those of $00F234.
 *
 * Cycles: the original's per path, $00F234 included.
 */
#include "../native.h"
#include "sor2.h"

enum {
    GROUP = 0xFFFFF100u,
};

uint32_t sor2_00f5b2_keep_distance(m68k_t *cpu) {
    const uint32_t sp = cpu->a[7];
    const uint32_t frame = sp - 4u - 20u; /* after MOVEM.L D1-D4/A0,-(A7) */
    nat_w32(cpu, frame + 0u, cpu->d[1]);
    nat_w32(cpu, frame + 4u, cpu->d[2]);
    nat_w32(cpu, frame + 8u, cpu->d[3]);
    nat_w32(cpu, frame + 12u, cpu->d[4]);
    nat_w32(cpu, frame + 16u, cpu->a[0]);
    const uint32_t self = cpu->a[2];
    const uint32_t slot = self - GROUP; /* SUBI.L */
    const uint16_t wanted = (uint16_t)((uint16_t)((uint16_t)slot >> 5) - 0x14u + nat_dw(cpu, 0u));
    cpu->d[4] = (slot & 0xFFFF0000u) | wanted;
    const uint8_t speed = nat_r8(cpu, self + 0xF3u);
    cpu->d[0] = nat_with_w(cpu->d[0], speed);
    nat_w16(cpu, self + 0xD6u, speed);
    cpu->a[7] = frame;
    /* MOVEM.L, MOVE.L, SUBI.L, LSR.W #5, SUBI.W, ADD.W, CLR.W, MOVE.B, MOVE.W, BSR */
    nat_spend(cpu, 48u + 4u + 16u + 16u + 8u + 4u + 4u + 12u + 12u + 18u);
    uint32_t cycles = sor2_00f234_pick_target(cpu) + 16u;
    if (cpu->faulted) return 0u;
    if ((nat_ccr(cpu) & NAT_C) != 0u) {
        cycles += 10u; /* BCS.S past ANDI #$FE,CCR (never on the route) */
    } else {
        const uint16_t distance = nat_dw(cpu, 0u);
        const uint16_t wanted_now = nat_dw(cpu, 4u); /* $00F234 restores D4 */
        cpu->d[2] = nat_with_w(cpu->d[2], distance);
        uint16_t off = (uint16_t)(distance - wanted_now);
        unsigned x = nat_ccr_sub16(distance, wanted_now) & NAT_X;
        cycles += 8u + 4u + 4u; /* BCS.S, MOVE.W, SUB.W */
        if ((off & 0x8000u) != 0u) {
            x = nat_ccr_sub16(0u, off) & NAT_X;
            off = (uint16_t)(0u - off);
            cycles += 8u + 4u; /* BPL.S, NEG.W */
        } else {
            cycles += 10u;
        }
        cycles += 8u; /* CMPI.W #3,D0 */
        if (off <= 3u) {
            nat_w16(cpu, self + 0xD6u, 6u);
            cycles += 8u + 16u;
        } else {
            cycles += 10u;
        }
        cycles += 4u; /* CMP.W D4,D2 */
        uint32_t result;
        unsigned flags;
        if (distance == wanted_now) {
            result = 0xFFFFFFFFu;
            flags = NAT_N;
            cycles += 10u + 4u; /* BEQ.S, MOVEQ #-1 */
        } else {
            const bool far = distance < wanted_now; /* BCS.S: carry of CMP */
            const bool bit0 = (nat_dw(cpu, 1u) & 1u) != 0u;
            /* away: too close and facing it (bit set), or too far and not */
            const bool stays = far ? !bit0 : bit0;
            cycles += 8u + (far ? 10u : 8u) + 4u + 10u; /* BEQ.S, BCS.S, MOVEQ #2, BTST #0 */
            if (stays) {
                result = 2u;
                flags = bit0 ? 0u : NAT_Z; /* BTST #0 */
                cycles += 10u;
            } else {
                result = 6u;
                flags = 0u;
                x = 0u; /* ADDQ.W #4: no carry */
                cycles += 8u + 4u + 10u; /* branch not taken, ADDQ.W, BRA.S */
            }
        }
        cpu->d[0] = result;
        nat_set_ccr(cpu, x | flags);
        cycles += 20u; /* ANDI #$FE,CCR */
    }
    cpu->d[1] = nat_r32(cpu, frame + 0u);
    cpu->d[2] = nat_r32(cpu, frame + 4u);
    cpu->d[3] = nat_r32(cpu, frame + 8u);
    cpu->d[4] = nat_r32(cpu, frame + 12u);
    cpu->a[0] = nat_r32(cpu, frame + 16u);
    cpu->a[7] = sp;
    return cycles + 52u; /* MOVEM.L */
}
