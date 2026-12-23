/* SoR1 batch 56: the frame of a player who is out, on the screen after the last stage. */
#include "sor1_game.h"

/* @routine $0189D6
 * One frame of sor1_player_out(), with $FE for the stage number, which is 7 after it. Whether
 * the player is done: not there, or in state 2. */
bool sor1_player_out_done(uint32_t player) {
    if (sor1_r8(player) == 0u) return true;
    sor1_w16(0xFFFF02u, 0x00FEu);
    sor1_player_out(player);
    sor1_w16(0xFFFF02u, 7u);
    sor1_w16(player + 0x54u, 0u);
    return sor1_r8(player + 0x30u) == 2u;
}
