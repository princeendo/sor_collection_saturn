/*
 * $0095E8 sor1_list_leave: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFB22 00 --set8 FFFB23 01 --set8 FFFB24 00 --set8 FFFB25 00 --set8 FFFB26 00 --set8 FFFB27 00 --set8 FFFB28 00 --set8 FFFB29 00 --set8 FFFB2A 00 --set8 FFFB2B 00 --set8 FFFB2C D9 --set8 FFFB2D 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFB22 00 --set8 FFFB23 02 --set8 FFFB24 D9 --set8 FFFB25 00 --set8 FFFB26 00 --set8 FFFB27 00 --set8 FFFB28 00 --set8 FFFB29 00 --set8 FFFB2A 00 --set8 FFFB2B 00 --set8 FFFB2C D9 --set8 FFFB2D 00 --setreg A0 FFFFD900
 * @mutant s/< 0xFFFB2Eu/< 0xFFFB2Cu/
 * @mutant s/0xFFFB22u) - 1u/0xFFFB22u) - 2u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_list_leave(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0095E8u, call, "sor1_list_leave", 0u)
