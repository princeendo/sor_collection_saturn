/*
 * $0063E4 sor1_frame_4_end: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD90A 04 --set8 FFFB22 00 --set8 FFFB23 02 --set8 FFFB24 D9 --set8 FFFB25 00 --set8 FFFB26 D9 --set8 FFFB27 80 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD90A 03 --set8 FFFB22 00 --set8 FFFB23 02 --set8 FFFB24 D9 --set8 FFFB25 00 --set8 FFFB26 D9 --set8 FFFB27 80 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD90A 05 --set8 FFFB22 00 --set8 FFFB23 02 --set8 FFFB24 D9 --set8 FFFB25 00 --set8 FFFB26 D9 --set8 FFFB27 80 --setreg A0 FFFFD900
 * @mutant s/== 4u) sor1_weapon_end/== 3u) sor1_weapon_end/
 * @mutant s/== 4u) sor1_weapon_end/>= 4u) sor1_weapon_end/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_frame_4_end(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0063E4u, call, "sor1_frame_4_end", 0u)
