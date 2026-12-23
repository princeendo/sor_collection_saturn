/*
 * $00791A sor1_box_791a: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD901 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD940 00 --set8 FFD91C 00 --set8 FFD91D 00 --set8 FFE002 01 --set8 FFE003 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFB910 01 --set8 FFB911 04 --set8 FFB914 00 --set8 FFB915 30 --set8 FFB918 00 --set8 FFB919 00 --set8 FFB902 02 --set8 FFB903 00 --set8 FFFB22 00 --set8 FFFB23 01 --set8 FFFB24 B9 --set8 FFFB25 00 --set8 FFD930 01 --set8 FFD941 00 --set8 FFE002 01 --set8 FFE003 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 00 --set8 FFD928 01 --set8 FFD929 00 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFD930 01 --set8 FFE002 01 --set8 FFE003 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFE02E 00 --set8 FFE02F 00 --set8 FFA010 11 --set8 FFD801 01 --set8 FFD812 00 --set8 FFD813 A0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD918 00 --set8 FFD919 50 --set8 FFD924 00 --set8 FFD925 01 --set8 FFD950 00 --set8 FFD947 02 --set8 FFD930 03 --set8 FFE002 01 --set8 FFE003 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFE02E 00 --set8 FFE02F 00 --set8 FFA010 11 --set8 FFD801 01 --set8 FFD812 00 --set8 FFD813 A0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD918 01 --set8 FFD919 00 --set8 FFD924 00 --set8 FFD925 01 --set8 FFD950 00 --set8 FFD947 02 --set8 FFD930 03 --set8 FFE002 01 --set8 FFE003 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFE002 04 --set8 FFE003 00 --set8 FFFF03 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD910 01 --set8 FFD911 00 --set8 FFE002 01 --set8 FFE003 00 --set8 FFD947 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD910 01 --set8 FFD911 00 --set8 FFE002 01 --set8 FFE003 00 --set8 FFD947 02 --setreg A0 FFFFD900
 * @mutant / sor1_box_791a(/,/^}/s/case 0u: sor1_box_start_792e(object); break;/case 0u: sor1_box_795a(object); break;/
 * @mutant / sor1_box_791a(/,/^}/s/case 1u: sor1_box_795a(object); break;/case 1u: sor1_count_47_end_7a62(object); break;/
 * @mutant / sor1_box_791a(/,/^}/s/case 2u: sor1_count_47_end_7a62(object); break;/case 2u: sor1_piece_falls(object); break;/
 * @mutant / sor1_box_791a(/,/^}/s/case 3u: sor1_piece_falls(object); break;/case 3u: sor1_count_47_end_7a62(object); break;/
 * @mutant s/^    sor1_passed_end(object);$/    ;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_box_791a(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00791Au, call, "sor1_box_791a", 0u)
