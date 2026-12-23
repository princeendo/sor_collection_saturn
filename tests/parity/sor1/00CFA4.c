/*
 * $00CFA4 sor1_colour_446: the colour A1. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFA01 00 --setreg A1 FFFFF41A
 * @mutant s/0x0446u/0x0444u/
 * @mutant s/sor1_w16(colour, 0x0446u);/sor1_w16(0xFFF416u, 0x0446u);/
 * @mutant s/^    sor1_w8(0xFFFA01u, 1u);/    ;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_colour_446(in->a[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x00CFA4u, call, "sor1_colour_446", 0u)
