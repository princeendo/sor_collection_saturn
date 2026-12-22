/*
 * $00354E sor1_take_34: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB856 00 --set8 FFB84B F3 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB934 07 --set8 FF0034 07 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB856 01 --set8 FFB84B F3 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB934 07 --set8 FF0034 07 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB856 00 --set8 FFB84B F7 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB934 07 --set8 FF0034 07 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB856 00 --set8 FFB84B F3 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB934 07 --set8 FF0034 07 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB856 00 --set8 FFB84B F3 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB934 00 --set8 FF0034 07 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB856 01 --set8 FFB84B F7 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB934 07 --set8 FF0034 07 --setreg A0 FFFFB800
 * @mutant s/0x56u) == 0u) sor1_w8/0x56u) != 0u) sor1_w8/
 * @mutant s/\& 4u) != 0u) return/\& 4u) == 0u) return/
 * @mutant s/if (other == 0u) return;//
 * @mutant s/if (value == 0u) return;//
 * @mutant s/0x4Bu) | 4u/0x4Bu) | 0u/
 * @mutant s/0x56u, value/0x56u, 1u/
 * @mutant s/sor1_r8(player + 0x4Bu) \& 4u);$/sor1_r8(player + 0x4Bu) \& 0xF4u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_take_34(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00354Eu, call, "sor1_take_34", 0u)
