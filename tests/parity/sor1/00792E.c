/*
 * $00792E sor1_box_start_792e: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD901 00 --set8 FFD93A 00 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD930 00 --set8 FFD909 00 --set8 FFD90B 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD901 00 --set8 FFD93A 00 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD930 00 --set8 FFD909 00 --set8 FFD90B 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD901 00 --set8 FFD93A 00 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD930 00 --set8 FFD909 00 --set8 FFD90B 04 --setreg A0 FFFFD900
 * @mutant s/^    solid_set(object);/    ;/
 * @mutant s/0x18u, 0xA0u);$/0x18u, 0xA8u);/
 * @mutant s/0x06E46Cu/0x06D2E6u/
 * @mutant s/object + 8u, 2u/object + 8u, 4u/
 * @mutant s/STATE, 3u);/STATE, 2u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_box_start_792e(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00792Eu, call, "sor1_box_start_792e", 0u)
