/*
 * $00BB62 sor2_player_down_out: the player in A2 (state 8), from the
 * player dispatchers, which read no register it leaves; work RAM and the
 * port writes are compared. Sweeps: the duel (nothing); the count +$3A
 * over 0-3 (the blink, the end); lives over -1 to 1 at the end (enter
 * again or the game over); continues 0-2 at the game over.
 *
 * @every 1
 * @nohold-every 4
 * @sweep 3A 0 0 --set8 FFFC18 00 --set8 FFFC19 02
 * @sweep 3A 0 3 --set8 3A 00 --set8 3B 00
 * @sweep 82 -1 1 --set8 3A 00 --set8 3B 01 --set8 82 00 --set8 83 00
 * @sweep A4 0 2 --set8 3A 00 --set8 3B 01 --set8 82 00 --set8 83 00 --set8 A4 00 --set8 A5 00
 * @mutant s/if (sor2_r16(GAME_MODE) == 2u) return;/if (sor2_r16(GAME_MODE) == 1u) return;/
 * @mutant s/(sor2_r8(self + OBJ_3A + 1u) \& 0x02u) != 0u/(sor2_r8(self + OBJ_3A + 1u) \& 0x04u) != 0u/
 * @mutant s/if ((int16_t)lives >= 0) {/if ((int16_t)lives > 0) {/
 * @mutant s/sor2_w8(ENTERING, 0xFFu);/sor2_w8(ENTERING, 0x01u);/
 * @mutant s/(sor2_r16(self + OBJ_CONTINUES) - 1u)/(sor2_r16(self + OBJ_CONTINUES) - 2u)/
 * @mutant s/const uint16_t count = (uint16_t)(sor2_r16(self + OBJ_3A) - 1u);/const uint16_t count = (uint16_t)(sor2_r16(self + OBJ_3A) - 2u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_player_down_out(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x00BB62u, call, "sor2_player_down_out", 2u)
