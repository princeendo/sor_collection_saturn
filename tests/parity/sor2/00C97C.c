/*
 * $00C97C sor2_player_land_score_state: the player in A2, from the player
 * dispatcher ($00B47A, $00B516), which reads no register it leaves.
 *
 * @route 2p-ms-air
 * @from 5900
 * @every 1
 * @sweep 18 -1 1
 * @sweep FFFC22 0 0 --or8 1E 01
 * @sweep FFFC22 0 0 --or8 49 80
 * @mutant s/OBJ_FRAME) == 1u/OBJ_FRAME) == 2u/
 * @mutant s/LANDING_POINTS = 0x00C97Bu/LANDING_POINTS = 0x00C97Au/
 * @mutant s/OBJ_FLAGS_49) \& ~0x80u)/OBJ_FLAGS_49) \& ~0x00u)/
 * @mutant s/sor2_add_score(self, LANDING_POINTS);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_player_land_score_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x00C97Cu, call, "sor2_player_land_score_state", 2u)
