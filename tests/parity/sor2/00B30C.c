/*
 * $00B30C sor2_player_air_attack: the player in A2, the dispatcher's D3.B (for
 * $004CBE). Its callers ($00B47A, $00B516) read no register it leaves;
 * work RAM and the sound requests are compared. Hit sounds that reach the
 * Z80 ($02xx, which poll its bus in the driver) replay like the rest.
 * The jump comes down to exactly 0, so the sweep 60 1 1 moves the
 * height's low word to check the height cleared on landing.
 *
 * @every 1
 * @from 2700
 * @route 2p-ms-air
 * @sweep 18 -2 2 --set8 4A 00
 * @sweep 60 1 1
 * @mutant s/stop - 1u/stop - 2u/
 * @mutant s/0x000Cu) return;/0x000Bu) return;/
 * @mutant s/nvz = vz + GRAVITY/nvz = vz + 0x00003000u/
 * @mutant s/OBJ_MOVE_X) + 4u/OBJ_MOVE_X) + 2u/
 * @mutant s/sor2_sound_request(0x0422u)/sor2_sound_request(0x0423u)/
 * @mutant s/sor2_w8(self + OBJ_9E, 0u);//
 * @mutant s/    sor2_w32(self + OBJ_Z, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_player_air_attack(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x00B30Cu, call, "sor2_player_air_attack", 2u)
