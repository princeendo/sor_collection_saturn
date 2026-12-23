/*
 * $001FE8 sor1_state_landed: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB80D 01 --set8 FFB830 14 --set8 FFB858 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80D 01 --set8 FFB830 15 --set8 FFB858 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80D 02 --set8 FFB830 14 --set8 FFB858 00 --setreg A0 FFFFB800
 * @mutant /sor1_state_landed(uint32_t player/,/^}/s/0x0Du/0x0Cu/
 * @mutant /sor1_state_landed(uint32_t player/,/^}/s/0xFEu/0xFFu/
 * @mutant /sor1_state_landed(uint32_t player/,/^}/s/0x12u/0x10u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_state_landed(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x001FE8u, call, "sor1_state_landed", 0u)
