/*
 * $002A14 sor1_state_2a14: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB841 01 --set8 FFB830 02 --set8 FFB858 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB841 01 --set8 FFB830 03 --set8 FFB858 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB841 02 --set8 FFB830 02 --set8 FFB858 00 --setreg A0 FFFFB800
 * @mutant /sor1_state_2a14(uint32_t player/,/^}/s/0x41u/0x42u/
 * @mutant /sor1_state_2a14(uint32_t player/,/^}/s/0x78u/0x76u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_state_2a14(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x002A14u, call, "sor1_state_2a14", 0u)
