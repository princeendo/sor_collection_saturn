/*
 * $001DAE-$001DC8: the enemy life bars of both players (task 11, EXP-0050
 * batch 5). Called once a frame from $007696.
 *
 * $001DCC (native, called as C) for player 1 (A3 = $FFEF00, VDP command
 * D1 = $51880003, tile D2.W = $87F8), then for player 2 (A3 += $100,
 * $51B20003, $87FC), which the original reaches by falling through: its
 * RTS is this routine's.
 *
 * When either player's bar would be drawn or cleared on the VDP
 * (sor2_001dcc_needs_vdp; player 1's part writes only its own +$9A, which
 * player 2's test does not read), the routine hands itself back at entry
 * (nat_decline), so the original runs as a real call and $001DCC is then
 * called by the 68000 code (and hands back in turn).
 *
 * Registers left: A3 = $FFFFF000, D1 and D2.W as above, the rest as
 * $001DCC leaves them; condition codes as $001DCC leaves them.
 *
 * Cycles: the original's, $001DCC included.
 */
#include "../native.h"
#include "sor2.h"

enum {
    ENTRY = 0x00001DAEu,
    PLAYER1 = 0xFFFFEF00u,
    PLAYER2 = 0xFFFFF000u,
};

uint32_t sor2_001dae_life_bars(m68k_t *cpu) {
    if (sor2_001dcc_needs_vdp(cpu, PLAYER1) || sor2_001dcc_needs_vdp(cpu, PLAYER2)) {
        return nat_decline(cpu, ENTRY);
    }
    cpu->a[3] = PLAYER1;
    cpu->d[1] = 0x51880003u;
    cpu->d[2] = nat_with_w(cpu->d[2], 0x87F8u);
    nat_set_ccr(cpu, (nat_ccr(cpu) & NAT_X) | NAT_N); /* MOVE.W #$87F8 */
    uint32_t cycles = 8u + 12u + 8u + 18u;              /* LEA, MOVE.L, MOVE.W, BSR */
    cycles += sor2_001dcc_life_bar(cpu) + 16u;
    cpu->a[3] = PLAYER2;
    cpu->d[1] = 0x51B20003u;
    cpu->d[2] = nat_with_w(cpu->d[2], 0x87FCu);
    nat_set_ccr(cpu, (nat_ccr(cpu) & NAT_X) | NAT_N);
    cycles += 8u + 12u + 8u; /* LEA, MOVE.L, MOVE.W */
    return cycles + sor2_001dcc_life_bar(cpu);
}
