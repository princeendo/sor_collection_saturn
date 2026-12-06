/*
 * $00B522 sor2_player_out: the player in A2 (state $3A), from the player
 * dispatchers ($00B44E, $00B4CC), which read no register it leaves; work
 * RAM and the port writes are compared. The sweep moves the blink count
 * +$3A over its bits 4-5.
 *
 * @every 1
 * @nohold-every 13
 * @sweep 3A 0 63 --step 3
 * @mutant s/(count \& 0x30u) == 0u/(count \& 0x20u) == 0u/
 * @mutant s/0x00820000u/0x00800000u/
 * @mutant s/cmd -= 0x00060000u;/cmd -= 0x00040000u;/
 * @mutant s/text = TEXT_BLANK;/text = TEXT_GAME_OVER;/
 * @mutant s/const uint16_t count = (uint16_t)(sor2_r16(self + OBJ_3A) + 1u);/const uint16_t count = (uint16_t)(sor2_r16(self + OBJ_3A) + 2u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_player_out(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x00B522u, call, "sor2_player_out", 2u)
