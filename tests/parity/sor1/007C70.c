/*
 * $007C70 sor1_press_part: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD950 B9 --set8 FFD951 00 --set8 FFB930 05 --set8 FFD918 00 --set8 FFD919 60 --set8 FFB918 00 --set8 FFB919 60 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD950 B9 --set8 FFD951 00 --set8 FFB930 07 --set8 FFD918 00 --set8 FFD919 60 --set8 FFB918 00 --set8 FFB919 60 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD950 B9 --set8 FFD951 00 --set8 FFB930 05 --set8 FFD918 00 --set8 FFD919 60 --set8 FFB918 00 --set8 FFB919 60 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD950 B9 --set8 FFD951 00 --set8 FFB930 06 --set8 FFD918 00 --set8 FFD919 60 --set8 FFB918 00 --set8 FFB919 78 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD950 B9 --set8 FFD951 00 --set8 FFB930 06 --set8 FFD918 00 --set8 FFD919 60 --set8 FFB918 00 --set8 FFB919 79 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD950 B9 --set8 FFD951 00 --set8 FFB930 07 --set8 FFD918 00 --set8 FFD919 60 --set8 FFB918 01 --set8 FFB919 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD950 B9 --set8 FFD951 00 --set8 FFB930 06 --set8 FFD918 00 --set8 FFD919 60 --set8 FFB918 00 --set8 FFB919 5D --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD950 B9 --set8 FFD951 00 --set8 FFB930 06 --set8 FFD918 00 --set8 FFD919 60 --set8 FFB918 00 --set8 FFB919 5E --set8 FFD901 00 --setreg A0 FFFFD900
 * @mutant / sor1_press_part(/,/^}/s/case 0u: press_part_start(object); break;/case 0u: press_part_step(object); break;/
 * @mutant / sor1_press_part(/,/^}/s/case 1u: press_part_step(object); break;/case 1u: press_part_start(object); break;/
 * @mutant s/-0x1B/-0x1A/
 * @mutant s/0x06E4A0u/0x06E46Cu/
 * @mutant s/^    bits_set(object, 0x40u);$/    ;/
 * @mutant s/^    press_part_step(object);/    ;/
 * @mutant s/state >= 7u/state >= 8u/
 * @mutant s/state == 6u/state == 5u/
 * @mutant s/+ 0x18u) >= sor1/+ 0x18u) > sor1/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_press_part(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x007C70u, call, "sor1_press_part", 0u)
