/*
 * $00938C sor1_enemy_make: the enemy A0; its animations A1, its tile word D1.
 *
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD949 00 --set8 FFFA60 03 --set8 FFFA61 04 --set8 FFFA62 05 --set8 FFFA63 01 --set8 FFFA64 00 --set8 FFFA65 02 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 03 --set8 FFFA6B 06 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD949 01 --set8 FFFA60 03 --set8 FFFA61 04 --set8 FFFA62 05 --set8 FFFA63 01 --set8 FFFA64 00 --set8 FFFA65 02 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 03 --set8 FFFA6B 06 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 21 --set8 FFD949 00 --set8 FFFA60 03 --set8 FFFA61 04 --set8 FFFA62 05 --set8 FFFA63 01 --set8 FFFA64 00 --set8 FFFA65 02 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 03 --set8 FFFA6B 06 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 21 --set8 FFD949 01 --set8 FFFA60 03 --set8 FFFA61 04 --set8 FFFA62 05 --set8 FFFA63 01 --set8 FFFA64 00 --set8 FFFA65 02 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 03 --set8 FFFA6B 06 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 22 --set8 FFD949 00 --set8 FFFA60 03 --set8 FFFA61 04 --set8 FFFA62 05 --set8 FFFA63 01 --set8 FFFA64 00 --set8 FFFA65 02 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 03 --set8 FFFA6B 06 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 22 --set8 FFD949 01 --set8 FFFA60 03 --set8 FFFA61 04 --set8 FFFA62 05 --set8 FFFA63 01 --set8 FFFA64 00 --set8 FFFA65 02 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 03 --set8 FFFA6B 06 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 23 --set8 FFD949 00 --set8 FFFA60 03 --set8 FFFA61 04 --set8 FFFA62 05 --set8 FFFA63 01 --set8 FFFA64 00 --set8 FFFA65 02 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 03 --set8 FFFA6B 06 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 23 --set8 FFD949 01 --set8 FFFA60 03 --set8 FFFA61 04 --set8 FFFA62 05 --set8 FFFA63 01 --set8 FFFA64 00 --set8 FFFA65 02 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 03 --set8 FFFA6B 06 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 24 --set8 FFD949 00 --set8 FFFA60 03 --set8 FFFA61 04 --set8 FFFA62 05 --set8 FFFA63 01 --set8 FFFA64 00 --set8 FFFA65 02 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 03 --set8 FFFA6B 06 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 24 --set8 FFD949 01 --set8 FFFA60 03 --set8 FFFA61 04 --set8 FFFA62 05 --set8 FFFA63 01 --set8 FFFA64 00 --set8 FFFA65 02 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 03 --set8 FFFA6B 06 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 25 --set8 FFD949 00 --set8 FFFA60 03 --set8 FFFA61 04 --set8 FFFA62 05 --set8 FFFA63 01 --set8 FFFA64 00 --set8 FFFA65 02 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 03 --set8 FFFA6B 06 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 25 --set8 FFD949 01 --set8 FFFA60 03 --set8 FFFA61 04 --set8 FFFA62 05 --set8 FFFA63 01 --set8 FFFA64 00 --set8 FFFA65 02 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 03 --set8 FFFA6B 06 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 26 --set8 FFD949 00 --set8 FFFA60 03 --set8 FFFA61 04 --set8 FFFA62 05 --set8 FFFA63 01 --set8 FFFA64 00 --set8 FFFA65 02 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 03 --set8 FFFA6B 06 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 26 --set8 FFD949 01 --set8 FFFA60 03 --set8 FFFA61 04 --set8 FFFA62 05 --set8 FFFA63 01 --set8 FFFA64 00 --set8 FFFA65 02 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 03 --set8 FFFA6B 06 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 27 --set8 FFD949 00 --set8 FFFA60 03 --set8 FFFA61 04 --set8 FFFA62 05 --set8 FFFA63 01 --set8 FFFA64 00 --set8 FFFA65 02 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 03 --set8 FFFA6B 06 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 27 --set8 FFD949 01 --set8 FFFA60 03 --set8 FFFA61 04 --set8 FFFA62 05 --set8 FFFA63 01 --set8 FFFA64 00 --set8 FFFA65 02 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 03 --set8 FFFA6B 06 --setreg A0 FFFFD900
 * @mutant s/kind \* 4u, 4u/kind * 2u, 4u/
 * @mutant s/- 0x20u);$/- 0x21u);/
 * @mutant s/^    sor1_enemy_reach(enemy);//
 * @mutant s/^    sor1_enemy_strength(enemy, kind);//
 * @mutant s/^    sor1_enemy_39(enemy, kind);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    uint16_t tile;
    const uint32_t animations = sor1_enemy_make(in->a[0], &tile);
    return animations == ref->end.a[1] && tile == (ref->end.d[1] & 0xFFFFu);
}

SOR1_PARITY_ENTRY(0x00938Cu, call, "sor1_enemy_make", 0u)
