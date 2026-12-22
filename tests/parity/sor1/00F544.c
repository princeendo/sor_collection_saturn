/*
 * $00F544 sor1_make_28: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB900 00
 * @sweep FFFF00 0 0 --set8 FFB900 01 --set8 FFB980 01 --set8 FFBA00 01 --set8 FFBA80 01 --set8 FFBB00 01 --set8 FFBB80 01 --set8 FFBC00 01 --set8 FFBC80 01 --set8 FFBD00 01 --set8 FFBD80 01 --set8 FFBE00 01 --set8 FFBE80 01 --set8 FFBF00 01 --set8 FFBF80 01 --set8 FFC000 01 --set8 FFC080 01 --set8 FFC100 01 --set8 FFC180 01 --set8 FFC200 01 --set8 FFC280 01 --set8 FFC300 01 --set8 FFC380 01 --set8 FFC400 01 --set8 FFC480 01 --set8 FFC500 01 --set8 FFC580 01 --set8 FFC600 01 --set8 FFC680 01 --set8 FFC700 01 --set8 FFC780 01 --set8 FFC800 01 --set8 FFC880 01
 * @mutant s/made, 0x28u/made, 0x29u/
 * @mutant s/0x42u, object/0x44u, object/
 * @mutant s/0x30u, 0x0500u/0x30u, 0x0501u/
 * @mutant s/if (!sor1_enemy_free(\&made)) return;/(void)sor1_enemy_free(\&made);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_make_28(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00F544u, call, "sor1_make_28", 0u)
