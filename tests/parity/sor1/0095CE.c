/*
 * $0095CE sor1_list_join: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFB24 00 --set8 FFFB25 00 --set8 FFFB26 00 --set8 FFFB27 00 --set8 FFFB28 00 --set8 FFFB29 00 --set8 FFFB2A 00 --set8 FFFB2B 00 --set8 FFFB2C 00 --set8 FFFB2D 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFB24 B9 --set8 FFFB25 00 --set8 FFFB26 00 --set8 FFFB27 00 --set8 FFFB28 00 --set8 FFFB29 00 --set8 FFFB2A 00 --set8 FFFB2B 00 --set8 FFFB2C 00 --set8 FFFB2D 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFB24 B9 --set8 FFFB25 00 --set8 FFFB26 B9 --set8 FFFB27 00 --set8 FFFB28 B9 --set8 FFFB29 00 --set8 FFFB2A B9 --set8 FFFB2B 00 --set8 FFFB2C 00 --set8 FFFB2D 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFB24 B9 --set8 FFFB25 00 --set8 FFFB26 B9 --set8 FFFB27 00 --set8 FFFB28 B9 --set8 FFFB29 00 --set8 FFFB2A B9 --set8 FFFB2B 00 --set8 FFFB2C B9 --set8 FFFB2D 00 --setreg A0 FFFFD900
 * @mutant s/< 0xFFFB2Eu/< 0xFFFB2Cu/
 * @mutant s/0xFFFB22u) + 1u/0xFFFB22u) + 2u/
 * @mutant s/(sor1_r16(at) == 0u)/(sor1_r16(at) != 0u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_list_join(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0095CEu, call, "sor1_list_join", 0u)
