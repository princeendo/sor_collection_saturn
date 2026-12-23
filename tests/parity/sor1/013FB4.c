/*
 * $013FB4 sor1_thrown_away: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB809 FD --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB809 02 --setreg A0 FFFFD900
 * @mutant s/0x5Cu) + 9u) \& 2u) != 0u/0x5Cu) + 9u) \& 1u) != 0u/
 * @mutant s/0u - 0x3000u : 0x3000u/0u - 0x3000u : 0x2000u/
 * @mutant s/0u - 0x3000u/0u - 0x2000u/
 * @mutant s/0xFFF80000u/0xFFF70000u/
 * @mutant s/0u - 0x40000u : 0x40000u/0u - 0x40000u : 0x30000u/
 * @mutant s/0u - 0x40000u/0u - 0x30000u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_thrown_away(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x013FB4u, call, "sor1_thrown_away", 0u)
