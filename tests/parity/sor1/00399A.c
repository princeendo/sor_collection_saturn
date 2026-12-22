/*
 * $00399A sor1_turn: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB854 00 --set8 FFB830 04 --set8 FFB809 20 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB854 00 --set8 FFB830 05 --set8 FFB809 22 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB854 04 --set8 FFB830 04 --set8 FFB809 20 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB854 04 --set8 FFB830 05 --set8 FFB809 22 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB854 08 --set8 FFB830 04 --set8 FFB809 20 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB854 08 --set8 FFB830 05 --set8 FFB809 22 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB854 0C --set8 FFB830 04 --set8 FFB809 20 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB854 0C --set8 FFB830 05 --set8 FFB809 22 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB854 F3 --set8 FFB830 04 --set8 FFB809 20 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB854 F3 --set8 FFB830 05 --set8 FFB809 22 --setreg A0 FFFFB800
 * @mutant s/0x0Cu) == 0u) return/0x0Fu) == 0u) return/
 * @mutant s/pad \& 4u) != 0u ? 1u/pad \& 8u) == 0u ? 1u/
 * @mutant s/left << 1/left/
 * @mutant s/0xFEu) | left/0xFFu) | left/
 * @mutant s/0xFDu) | left/0xFFu) | left/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_turn(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00399Au, call, "sor1_turn", 0u)
