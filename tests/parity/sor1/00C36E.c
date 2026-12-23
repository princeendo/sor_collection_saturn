/*
 * $00C36E sor1_title_texts: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD901 F0 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 05 --setreg A0 FFFFD900
 * @mutant s/x80u) == 0u; }/x80u) != 0u; }/
 * @mutant s/ke(1u, j/ke(2u, j/
 * @mutant s/ ? 0x81u : / ? 0x82u : /
 * @mutant s/ : 0x77u);/ : 0x78u);/
 * @mutant s/N, 1u) &/N, 2u) \&/
 * @mutant s/ & 0x80u) =/ \& 0x81u) =/
 * @mutant s/== 0u; }/== 1u; }/
 * @mutant s/p, 0u, &/p, 1u, \&/
 * @mutant s/^    (void)sor1_object_find(group, 0u, &object);$//
 * @mutant s/^    sor1_w8(object, type);$//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_title_texts(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00C36Eu, call, "sor1_title_texts", 0u)
