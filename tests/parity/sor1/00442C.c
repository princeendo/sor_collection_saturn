/*
 * $00442C sor1_player_move: the object A0. No result.
 *
 * @sweep FFB809 0 0 --set8 FFB809 17 --set8 FFB808 00 --set8 FFB859 80 --set8 FFB889 17 --set8 FFB888 00 --set8 FFB8D9 80
 * @mutant s/axis < 12u/axis < 8u/
 * @mutant s/== 0x14u/== 0x18u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_player_move(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00442Cu, call, "sor1_player_move", 0u)
