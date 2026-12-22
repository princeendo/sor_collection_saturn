/*
 * $003448 sor1_life_take: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFF20 00 --set8 FFFF21 11 --set8 FFFF22 22 --set8 FFFF23 00 --set8 FFFF24 33 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFFF20 01 --set8 FFFF21 11 --set8 FFFF22 22 --set8 FFFF23 01 --set8 FFFF24 33 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFFF20 02 --set8 FFFF21 11 --set8 FFFF22 22 --set8 FFFF23 02 --set8 FFFF24 33 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFFF20 00 --set8 FFFF21 11 --set8 FFFF22 22 --set8 FFFF23 00 --set8 FFFF24 33 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFFF20 01 --set8 FFFF21 11 --set8 FFFF22 22 --set8 FFFF23 01 --set8 FFFF24 33 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFFF20 02 --set8 FFFF21 11 --set8 FFFF22 22 --set8 FFFF23 02 --set8 FFFF24 33 --setreg A0 FFFFB880
 * @mutant s/0xB800u ? 0xFFFF21u : 0xFFFF24u/0xB880u ? 0xFFFF21u : 0xFFFF24u/
 * @mutant s/end - 1u) != 0u/end - 1u) != 1u/
 * @mutant s/end, 0x0Cu/end, 0x0Bu/
 * @mutant s/    sor1_panel_counts(player);/    (void)0;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_life_take(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x003448u, call, "sor1_life_take", 0u)
