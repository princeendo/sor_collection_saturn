/*
 * $00552C-$005618: an object (A2) that is held or holding another object
 * starts its throw (task 11, EXP-0050 batch 5). Called from the player's
 * handler about five times a frame.
 *
 * D6.B = +$49 of A2. Bit 4 set (A2 is held, $0052B4) or bit 5 set (A2
 * holds +$86): the routine runs the enemy handler at $011BA2, sets A2's
 * animation and state from the partner's facing, and returns past its
 * caller (ADDQ.W #4,A7; RTS). Those paths (7 and 7 calls on the route)
 * are handed back at entry (nat_decline), before anything changes: the
 * caller then makes the 68000 call. With both bits clear the routine
 * returns at once, which is all the native code does.
 *
 * Registers left: D6.B = +$49 of A2.
 *
 * Condition codes: from BTST #5,D6 (Z set), N from MOVE.B, V C clear, X as
 * on entry.
 *
 * Cycles: MOVE.B 12, BTST 10, BEQ.W taken 10, BTST 10, BNE.S not taken 8.
 */
#include "../native.h"
#include "sor2.h"

enum { ENTRY = 0x0000552Cu };

uint32_t sor2_00552c_grab_check(m68k_t *cpu) {
    const uint8_t flags = nat_r8(cpu, cpu->a[2] + 0x49u);
    if ((flags & 0x30u) != 0u) return nat_decline(cpu, ENTRY);
    cpu->d[6] = nat_with_b(cpu->d[6], flags);
    nat_set_ccr(cpu, (nat_ccr(cpu) & NAT_X) | (nat_ccr_nz8(flags) & NAT_N) | NAT_Z);
    return 12u + 10u + 10u + 10u + 8u;
}
