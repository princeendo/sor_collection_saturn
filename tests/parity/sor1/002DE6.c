/*
 * $002DE6 sor1_state_go_side: the player A0, the state D0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB830 01 --set8 FFB858 02 --set8 FFB85A 01 --set8 FFB85B 07 --setreg D0 4 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 00 --set8 FFB858 02 --set8 FFB85A 01 --set8 FFB85B 07 --setreg D0 4 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 05 --set8 FFB858 02 --set8 FFB85A 01 --set8 FFB85B 07 --setreg D0 60 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 62 --set8 FFB858 02 --set8 FFB85A 01 --set8 FFB85B 07 --setreg D0 60 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB830 03 --set8 FFB858 02 --set8 FFB85A 01 --set8 FFB85B 07 --setreg D0 2 --setreg A0 FFFFB800
 * @mutant /sor1_state_go_side(uint32_t player/,/^}/s/faced(player, state)/state/
 * @mutant /sor1_state_go_side(uint32_t player/,/^}/s/faced(player, state)/(uint8_t)(faced(player, state) + 1u)/
 * @mutant s/0x30u) & 1u)/0x30u) \& 2u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_state_go_side(in->a[0], (uint8_t)in->d[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x002DE6u, call, "sor1_state_go_side", 0u)
