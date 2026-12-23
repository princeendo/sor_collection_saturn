/*
 * $005D7C sor1_weapon_end: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFB22 00 --set8 FFFB23 02 --set8 FFFB24 D9 --set8 FFFB25 00 --set8 FFFB26 D9 --set8 FFFB27 80 --setreg A0 FFFFD900
 * @mutant s/^    sor1_object_end(object);$/    ;/
 * @mutant s/^    sor1_list_leave(object);$/    ;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_weapon_end(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x005D7Cu, call, "sor1_weapon_end", 0u)
