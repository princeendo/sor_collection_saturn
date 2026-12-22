/*
 * $010D1A sor1_player_in: no argument: player 2; D7 0 when in play.
 *
 * @sweep FFFF00 0 0 --set8 FFB880 00
 * @sweep FFFF00 0 0 --set8 FFB880 01
 * @sweep FFFF00 0 0 --set8 FFB880 02
 * @mutant s/r8(player) == 1u/r8(player) != 0u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)in;
    return sor1_player_in(0xFFB880u) == (ref->end.d[7] == 0u);
}

SOR1_PARITY_ENTRY(0x010D1Au, call, "sor1_player_in", 0u)
