/*
 * $006C6E sor1_container_end: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD900 45 --set8 FFFB22 00 --set8 FFFB23 02 --set8 FFFB24 D9 --set8 FFFB25 00 --set8 FFFB26 D9 --set8 FFFB27 80 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 44 --set8 FFFB22 00 --set8 FFFB23 02 --set8 FFFB24 D9 --set8 FFFB25 00 --set8 FFFB26 D9 --set8 FFFB27 80 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 11 --set8 FFFB22 00 --set8 FFFB23 02 --set8 FFFB24 D9 --set8 FFFB25 00 --set8 FFFB26 D9 --set8 FFFB27 80 --setreg A0 FFFFD900
 * @mutant s/== 0x45u) sor1_list_leave/== 0x44u) sor1_list_leave/
 * @mutant s/if (sor1_r8(object) == 0x45u) sor1_list_leave/sor1_list_leave/
 * @mutant s/^    (void)sor1_fill128(object, 0u);/    ;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_container_end(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x006C6Eu, call, "sor1_container_end", 0u)
