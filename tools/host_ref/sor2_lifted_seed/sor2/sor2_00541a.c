/*
 * $00541A-$00552A: an object (A2) whose +$49 bit 2 is set (it has been
 * hit) starts its reaction (task 11, EXP-0050 batch 5). Called from the
 * player's handler.
 *
 * D6.B = +$49 of A2. Bit 2 set: the routine clears the hit flags, picks a
 * new animation and state, may run the enemy handler at $011BA2, and on
 * every path returns past its caller (ADDQ.W #4,A7; RTS). That path (66
 * calls on the route) is handed back at entry (nat_decline), before
 * anything changes: the caller then makes the 68000 call. With bit 2
 * clear the routine returns at once, which is all the native code does.
 *
 * Registers left: D6.B = +$49 of A2.
 *
 * Condition codes: from BTST #2,D6 (Z set), N from MOVE.B, V C clear, X as
 * on entry.
 *
 * Cycles: MOVE.B 12, BTST 10, BNE.S not taken 8.
 */
#include "../native.h"
#include "sor2.h"

enum { ENTRY = 0x0000541Au };

uint32_t sor2_00541a_hit_check(m68k_t *cpu) {
    const uint8_t flags = nat_r8(cpu, cpu->a[2] + 0x49u);
    if ((flags & 0x04u) != 0u) return nat_decline(cpu, ENTRY);
    cpu->d[6] = nat_with_b(cpu->d[6], flags);
    nat_set_ccr(cpu, (nat_ccr(cpu) & NAT_X) | (nat_ccr_nz8(flags) & NAT_N) | NAT_Z);
    return 12u + 10u + 8u;
}
