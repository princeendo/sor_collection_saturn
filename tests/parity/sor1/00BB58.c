/*
 * $00BB58 sor1_title_8e: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD901 00 --set8 FFD958 00 --set8 FFD90A 07 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD901 00 --set8 FFD958 01 --set8 FFD90A 07 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --setreg A0 FFFFD900
 * @mutant s/u) != 0u/u) == 0u/
 * @mutant s/+ 0x58u) == 0u ? 0xB/+ 0x58u) != 0u ? 0xB/
 * @mutant s/u) != 0u) retu/u) != 1u) retu/
 * @mutant s/u) == 0u ? 0xB/u) == 1u ? 0xB/
 * @mutant s/ ? 0xB4u : / ? 0xB5u : /
 * @mutant s/ : 0xDEu, 0/ : 0xDFu, 0/
 * @mutant s/u, 0x0Au, 8/u, 0xBu, 8/
 * @mutant s/u, 8u, 0/u, 9u, 0/
 * @mutant s/u, 0x822Fu, 0/u, 0x8230u, 0/
 * @mutant s/0x822Fu, 0u);/0x822Fu, 1u);/
 * @mutant s/ + 0x30u) !/ + 0x32u) !/
 * @mutant s/r1_r8(object + 0x58u) == 0u ? 0xB4u/r1_r8(object + 0x5Au) == 0u ? 0xB4u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_title_8e(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00BB58u, call, "sor1_title_8e", 0u)
