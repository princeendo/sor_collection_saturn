/*
 * $0077D4-$007800: move a player's shown life toward its life (task 11,
 * EXP-0050 batch 5). Called twice a frame from $00767A/$00768E with A2 the
 * player ($FFEF00, $FFF000), and from $0087C2/$0087D6.
 *
 * Nothing happens for a player whose +$00 is $36 or more. Otherwise D3 =
 * $87D187D9 (tiles of the bar) and D2.W = the life +$80; when the shown
 * life +$A8 differs, it is moved one step toward it (+2 up, -1 down) and
 * the bar redrawn on the VDP through $001D3E: that case (220 calls on the
 * route) is handed back at entry (nat_decline), before anything changes,
 * so the original runs as a real call. (Run inside the native call from
 * $0077EE instead, nat_tail, it made the translated run's frame timing
 * differ from the interpreter's: EXP-0050 batch 5.)
 *
 * Registers left as the original leaves them: D2.W and D3 as above.
 *
 * Condition codes: from CMPI.W #$36 or CMP.W (Z set), X as on entry.
 *
 * Cycles: the original's per path.
 */
#include "../native.h"
#include "sor2.h"

enum { ENTRY = 0x000077D4u };

uint32_t sor2_0077d4_life_step(m68k_t *cpu) {
    const uint32_t player = cpu->a[2];
    const unsigned x = nat_ccr(cpu) & NAT_X;
    const uint16_t state = nat_r16(cpu, player);
    if (state >= 0x36u) {
        nat_set_ccr(cpu, x | nat_ccr_cmp16(state, 0x36u));
        return 16u + 8u; /* CMPI.W, BCS.S not taken; RTS */
    }
    const uint16_t life = nat_r16(cpu, player + 0x80u);
    const uint16_t shown = nat_r16(cpu, player + 0xA8u);
    if (life != shown) return nat_decline(cpu, ENTRY);
    cpu->d[3] = 0x87D187D9u;
    cpu->d[2] = nat_with_w(cpu->d[2], life);
    nat_set_ccr(cpu, x | NAT_Z); /* CMP.W of equal words */
    /* CMPI.W, BCS.S, MOVE.L, MOVE.W, CMP.W, BEQ.S; RTS */
    return 16u + 10u + 12u + 12u + 12u + 10u;
}
