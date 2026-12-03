/*
 * $00E610 / $00E624: is player 1 / player 2 in play? (task 11, EXP-0050
 * batch 5). Called by the enemy scripts ($00DF6E, as C) and enemy code.
 *
 * The player's word +$00 ($FFEF00 / $FFF000) nonzero and below $32: carry
 * clear (ANDI #$FE,CCR); else carry set (ORI #1,CCR).
 *
 * Condition codes: from TST.W (zero: Z set) or CMPI.W #$32, then C as
 * above; X as on entry. No register changes.
 *
 * Cycles: TST.W 12, BEQ.S 10 / 8, CMPI.W 16, BCC.S 10 / 8, ANDI or ORI to
 * CCR 20 (the RTS excluded).
 */
#include "../native.h"
#include "sor2.h"

uint32_t sor2_player_in_play(m68k_t *cpu, uint32_t player) {
    const unsigned x = nat_ccr(cpu) & NAT_X;
    const uint16_t state = nat_r16(cpu, player);
    if (state == 0u) {
        nat_set_ccr(cpu, x | NAT_Z | NAT_C);
        return 12u + 10u + 20u;
    }
    const unsigned ccr = x | nat_ccr_cmp16(state, 0x32u);
    if (state >= 0x32u) {
        nat_set_ccr(cpu, ccr | NAT_C);
        return 12u + 8u + 16u + 10u + 20u;
    }
    nat_set_ccr(cpu, ccr & ~NAT_C);
    return 12u + 8u + 16u + 8u + 20u;
}

uint32_t sor2_00e610_player1_in_play(m68k_t *cpu) {
    return sor2_player_in_play(cpu, 0xFFFFEF00u);
}

uint32_t sor2_00e624_player2_in_play(m68k_t *cpu) {
    return sor2_player_in_play(cpu, 0xFFFFF000u);
}
