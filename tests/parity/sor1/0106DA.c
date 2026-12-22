/*
 * $0106DA sor1_player_cry_2: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB850 00 --setreg A0 FFB800
 * @sweep FFFF00 0 0 --set8 FFB850 01 --setreg A0 FFB800
 * @sweep FFFF00 0 0 --set8 FFB850 02 --setreg A0 FFB800
 * @mutant s/0x0106E6u/0x0106E7u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_player_cry_2(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0106DAu, call, "sor1_player_cry_2", 0u)
