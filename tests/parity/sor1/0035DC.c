/*
 * $0035DC sor1_player_cry: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB850 00 --set8 FFB851 00 --setreg A0 FFB800
 * @sweep FFFF00 0 0 --set8 FFB850 01 --set8 FFB851 00 --setreg A0 FFB800
 * @sweep FFFF00 0 0 --set8 FFB850 02 --set8 FFB851 00 --setreg A0 FFB800
 * @mutant s/0x0106D6u/0x0106D7u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_player_cry(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0035DCu, call, "sor1_player_cry", 0u)
