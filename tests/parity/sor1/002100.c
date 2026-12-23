/*
 * $002100 sor1_state_leap: the player A0. No result. No route runs it: replayed at the calls of $001FC0, which the same table gives.
 *
 * @capture-at 001FC0
 * @sweep FFFF00 0 0 --set8 FFB80D 01 --set8 FFB830 1A --set8 FFB858 00 --set8 FFB85A 01 --set8 FFB85B 09 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80D 02 --set8 FFB830 1A --set8 FFB858 00 --set8 FFB85A 01 --set8 FFB85B 09 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80D 01 --set8 FFB830 1B --set8 FFB858 02 --set8 FFB85A 01 --set8 FFB85B 09 --setreg A0 FFFFB800
 * @mutant /sor1_state_leap(uint32_t player/,/^}/s/0x0Du/0x0Cu/
 * @mutant /sor1_state_leap(uint32_t player/,/^}/s/0xFFF9C000u/0xFFF9D000u/
 * @mutant /sor1_state_leap(uint32_t player/,/^}/s/0x24u/0x20u/
 * @mutant /sor1_state_leap(uint32_t player/,/^}/s/next(player)/faced(player, 0u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_state_leap(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x002100u, call, "sor1_state_leap", 0u)
