/*
 * $005C46 sor1_weapon_start_5c46: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD901 00 --set8 FFD930 00 --set8 FFD908 00 --set8 FFD909 00 --set8 FFD934 99 --set8 FFFF03 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD901 BF --set8 FFD930 01 --set8 FFD908 00 --set8 FFD909 00 --set8 FFD934 99 --set8 FFFF03 04 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD901 10 --set8 FFD930 00 --set8 FFD908 00 --set8 FFD909 00 --set8 FFD934 99 --set8 FFFF03 07 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD901 00 --set8 FFD908 00 --set8 FFD909 00 --set8 FFFB22 00 --set8 FFFB23 01 --set8 FFFB26 D9 --set8 FFFB27 00 --setreg A0 FFFFD900
 * @mutant s/object, 5u, 0x06FA06u/object, 4u, 0x06FA06u/
 * @mutant s/0x06FA06u/0x06FA0Au/
 * @mutant s/^    sor1_list_leave(object);$//
 * @mutant s/^    sor1_stage_flags(object);//
 * @mutant s/0x34u, damage/0x35u, damage/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_weapon_start_5c46(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x005C46u, call, "sor1_weapon_start_5c46", 0u)
