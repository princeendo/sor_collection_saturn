/*
 * $0061BE sor1_weapon_piece: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFE02E 00 --set8 FFE02F 00 --set8 FFA010 11 --set8 FFD801 01 --set8 FFD812 00 --set8 FFD813 A0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD918 00 --set8 FFD919 50 --set8 FFD930 00 --set8 FFD951 00 --set8 FFD952 B8 --set8 FFD953 00 --set8 FFD950 00 --set8 FFD97C 00 --set8 FFE002 01 --set8 FFE003 00 --set8 FFD924 00 --set8 FFD925 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFFB23 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFE02E 00 --set8 FFE02F 00 --set8 FFA010 11 --set8 FFD801 01 --set8 FFD812 00 --set8 FFD813 A0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD918 00 --set8 FFD919 50 --set8 FFD930 01 --set8 FFD951 00 --set8 FFD952 B8 --set8 FFD953 00 --set8 FFD950 00 --set8 FFD97C 00 --set8 FFE002 01 --set8 FFE003 00 --set8 FFD924 00 --set8 FFD925 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFFB23 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFE02E 00 --set8 FFE02F 00 --set8 FFA010 11 --set8 FFD801 01 --set8 FFD812 00 --set8 FFD813 A0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD918 00 --set8 FFD919 50 --set8 FFD930 01 --set8 FFD951 00 --set8 FFD952 B8 --set8 FFD953 00 --set8 FFD950 00 --set8 FFD97C 00 --set8 FFE002 04 --set8 FFE003 00 --set8 FFD924 00 --set8 FFD925 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFFB23 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD97C 05 --set8 FFD930 01 --set8 FFD950 00 --set8 FFD951 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFE002 01 --set8 FFE003 00 --setreg A0 FFFFD900
 * @mutant / sor1_weapon_piece(/,/^}/s/case 0u: sor1_piece_start(object); break;/case 0u: sor1_piece_fall(object); break;/
 * @mutant / sor1_weapon_piece(/,/^}/s/case 1u: sor1_piece_fall(object); break;/case 1u: sor1_piece_start(object); break;/
 * @mutant s/^    sor1_untaken_end(object);$/    ;/
 * @mutant s/^    sor1_w8(object + 0x7Cu, 0u);$/    ;/
 * @mutant s/^    weapon_after(object);$/    ;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_weapon_piece(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0061BEu, call, "sor1_weapon_piece", 0u)
