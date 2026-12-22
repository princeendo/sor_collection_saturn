/*
 * $010CF4 sor1_players_in: no argument; D7 0 when they are.
 *
 * @sweep FFFF00 0 0 --set8 FFFF18 00 --set8 FFB800 00 --set8 FFB880 00
 * @sweep FFFF00 0 0 --set8 FFFF18 00 --set8 FFB800 00 --set8 FFB880 01
 * @sweep FFFF00 0 0 --set8 FFFF18 00 --set8 FFB800 01 --set8 FFB880 00
 * @sweep FFFF00 0 0 --set8 FFFF18 00 --set8 FFB800 01 --set8 FFB880 01
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFB800 00 --set8 FFB880 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFB800 00 --set8 FFB880 01
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFB800 01 --set8 FFB880 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FFB800 01 --set8 FFB880 01
 * @sweep FFFF00 0 0 --set8 FFFF18 02 --set8 FFB800 00 --set8 FFB880 00
 * @sweep FFFF00 0 0 --set8 FFFF18 02 --set8 FFB800 00 --set8 FFB880 01
 * @sweep FFFF00 0 0 --set8 FFFF18 02 --set8 FFB800 01 --set8 FFB880 00
 * @sweep FFFF00 0 0 --set8 FFFF18 02 --set8 FFB800 01 --set8 FFB880 01
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFB800 00 --set8 FFB880 00
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFB800 00 --set8 FFB880 01
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFB800 01 --set8 FFB880 00
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FFB800 01 --set8 FFB880 01
 * @mutant s/playing != 0u \&\& ((/((/
 * @mutant s/((playing \& 1u) == 0u || sor1/(sor1/
 * @mutant s/((playing \& 2u) == 0u || sor1/(sor1/
 * @mutant s/sor1_player_in(0xFFB800u)/true/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)in;
    return sor1_players_in() == (ref->end.d[7] == 0u);
}

SOR1_PARITY_ENTRY(0x010CF4u, call, "sor1_players_in", 0u)
