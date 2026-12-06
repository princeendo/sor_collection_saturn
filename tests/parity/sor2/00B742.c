/*
 * $00B742 sor2_player_continue: the player in A2, the other player in A1
 * (for $00B776), the buttons in D7.W (state $38), from the player
 * dispatchers, which read no register it leaves; work RAM and the port
 * writes are compared. Sweeps: start on yes (it joins again), B on no
 * (out), up and down from each choice, and no button.
 *
 * @every 1
 * @nohold-every 1
 * @sweep 3A 0 0 --set8 3A 00 --setreg D7 0080
 * @sweep 3A 0 0 --set8 3A FF --setreg D7 0010
 * @sweep 3A 0 0 --set8 3A 00 --setreg D7 0001
 * @sweep 3A 0 0 --set8 3A FF --setreg D7 0002
 * @sweep 3A 0 0 --set8 3A FF --setreg D7 0000
 * @mutant s/(buttons \& 0xF0u) != 0u/(buttons \& 0xE0u) != 0u/
 * @mutant s/if (sor2_r8(self + OBJ_3A) == 0u) {/if (sor2_r8(self + OBJ_3A) != 0u) {/
 * @mutant s/(buttons \& 0x03u) != 0u/(buttons \& 0x01u) != 0u/
 * @mutant s/? 0x18u : 0x08u/? 0x08u : 0x18u/
 * @mutant s/self == PLAYER1 ? CURSOR1 : CURSOR2/self == PLAYER1 ? CURSOR2 : CURSOR1/
 * @mutant s/sor2_w8(cursor + 0x1Eu, 0x10u);/sor2_w8(cursor + 0x1Eu, 0x00u);/
 * @mutant s/sor2_w16(self + OBJ_CONTINUES, 0xFFFFu);/sor2_w16(self + OBJ_CONTINUES, 0u);/
 * @mutant s/sor2_w16(cursor + 0x0Cu, 0x96u);/sor2_w16(cursor + 0x0Cu, 0x97u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_player_continue(in->a[2], in->a[1], (uint16_t)in->d[7]);
    return true;
}

SOR2_PARITY_ENTRY(0x00B742u, call, "sor2_player_continue", 2u)
