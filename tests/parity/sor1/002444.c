/*
 * $002444 sor1_state_2444: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB80D 01 --set8 FFB830 6A --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80D 01 --set8 FFB830 6B --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80D 02 --set8 FFB830 6A --setreg A0 FFFFB800
 * @mutant /sor1_state_2444(uint32_t player/,/^}/s/0x0Du/0x0Cu/
 * @mutant /sor1_state_2444(uint32_t player/,/^}/s/0x60u/0x62u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_state_2444(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x002444u, call, "sor1_state_2444", 0u)
