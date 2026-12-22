/*
 * $0107F2 sor1_players_start: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFFF18 00
 * @sweep FFFF00 0 0 --set8 FFFF18 01
 * @sweep FFFF00 0 0 --set8 FFFF18 02
 * @sweep FFFF00 0 0 --set8 FFFF18 03
 * @mutant s/i \* 3u, 2u/i * 2u, 2u/
 * @mutant s/>> i \& 1u) == 0u/>> i \& 1u) == 1u/
 * @mutant s/0xFFFF1Eu + i/0xFFFF1Eu/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_players_start();
    return true;
}

SOR1_PARITY_ENTRY(0x0107F2u, call, "sor1_players_start", 0u)
