/*
 * $002180 sor1_state_landed_armed: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB80D 01 --set8 FFB830 40 --set8 FFB858 00 --set8 FFB860 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80D 01 --set8 FFB830 40 --set8 FFB858 00 --set8 FFB860 0A --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80D 01 --set8 FFB830 41 --set8 FFB858 00 --set8 FFB860 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80D 01 --set8 FFB830 41 --set8 FFB858 00 --set8 FFB860 0A --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80D 02 --set8 FFB830 40 --set8 FFB858 00 --set8 FFB860 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80D 02 --set8 FFB830 40 --set8 FFB858 00 --set8 FFB860 0A --setreg A0 FFFFB800
 * @mutant /sor1_state_landed_armed(uint32_t player/,/^}/s/0x0Du/0x0Cu/
 * @mutant /sor1_state_landed_armed(uint32_t player/,/^}/s/0xFEu/0xFFu/
 * @mutant /sor1_state_landed_armed(uint32_t player/,/^}/s/0x10u/0x12u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_state_landed_armed(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x002180u, call, "sor1_state_landed_armed", 0u)
