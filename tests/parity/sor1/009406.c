/*
 * $009406 sor1_enemy_tile: the enemy A0, its kind D6; the tile word D1.
 *
 * @sweep FFFF00 0 0 --set8 FFD949 00 --set8 FFFA60 03 --set8 FFFA61 04 --set8 FFFA62 05 --set8 FFFA63 01 --set8 FFFA64 00 --set8 FFFA65 02 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 03 --set8 FFFA6B 06 --setreg A0 FFD900 --setreg D6 0
 * @sweep FFFF00 0 0 --set8 FFD949 00 --set8 FFFA60 03 --set8 FFFA61 04 --set8 FFFA62 05 --set8 FFFA63 01 --set8 FFFA64 00 --set8 FFFA65 02 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 06 --set8 FFFA6B 00 --setreg A0 FFD900 --setreg D6 0
 * @sweep FFFF00 0 0 --set8 FFD949 00 --set8 FFFA60 03 --set8 FFFA61 04 --set8 FFFA62 05 --set8 FFFA63 01 --set8 FFFA64 00 --set8 FFFA65 02 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 03 --set8 FFFA6B 06 --setreg A0 FFD900 --setreg D6 1
 * @sweep FFFF00 0 0 --set8 FFD949 00 --set8 FFFA60 03 --set8 FFFA61 04 --set8 FFFA62 05 --set8 FFFA63 01 --set8 FFFA64 00 --set8 FFFA65 02 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 06 --set8 FFFA6B 00 --setreg A0 FFD900 --setreg D6 1
 * @sweep FFFF00 0 0 --set8 FFD949 00 --set8 FFFA60 03 --set8 FFFA61 04 --set8 FFFA62 05 --set8 FFFA63 01 --set8 FFFA64 00 --set8 FFFA65 02 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 03 --set8 FFFA6B 06 --setreg A0 FFD900 --setreg D6 2
 * @sweep FFFF00 0 0 --set8 FFD949 00 --set8 FFFA60 03 --set8 FFFA61 04 --set8 FFFA62 05 --set8 FFFA63 01 --set8 FFFA64 00 --set8 FFFA65 02 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 06 --set8 FFFA6B 00 --setreg A0 FFD900 --setreg D6 2
 * @sweep FFFF00 0 0 --set8 FFD949 00 --set8 FFFA60 03 --set8 FFFA61 04 --set8 FFFA62 05 --set8 FFFA63 01 --set8 FFFA64 00 --set8 FFFA65 02 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 03 --set8 FFFA6B 06 --setreg A0 FFD900 --setreg D6 3
 * @sweep FFFF00 0 0 --set8 FFD949 00 --set8 FFFA60 03 --set8 FFFA61 04 --set8 FFFA62 05 --set8 FFFA63 01 --set8 FFFA64 00 --set8 FFFA65 02 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 06 --set8 FFFA6B 00 --setreg A0 FFD900 --setreg D6 3
 * @sweep FFFF00 0 0 --set8 FFD949 00 --set8 FFFA60 03 --set8 FFFA61 04 --set8 FFFA62 05 --set8 FFFA63 01 --set8 FFFA64 00 --set8 FFFA65 02 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 03 --set8 FFFA6B 06 --setreg A0 FFD900 --setreg D6 4
 * @sweep FFFF00 0 0 --set8 FFD949 00 --set8 FFFA60 03 --set8 FFFA61 04 --set8 FFFA62 05 --set8 FFFA63 01 --set8 FFFA64 00 --set8 FFFA65 02 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 06 --set8 FFFA6B 00 --setreg A0 FFD900 --setreg D6 4
 * @sweep FFFF00 0 0 --set8 FFD949 00 --set8 FFFA60 03 --set8 FFFA61 04 --set8 FFFA62 05 --set8 FFFA63 01 --set8 FFFA64 00 --set8 FFFA65 02 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 03 --set8 FFFA6B 06 --setreg A0 FFD900 --setreg D6 5
 * @sweep FFFF00 0 0 --set8 FFD949 00 --set8 FFFA60 03 --set8 FFFA61 04 --set8 FFFA62 05 --set8 FFFA63 01 --set8 FFFA64 00 --set8 FFFA65 02 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 06 --set8 FFFA6B 00 --setreg A0 FFD900 --setreg D6 5
 * @sweep FFFF00 0 0 --set8 FFD949 00 --set8 FFFA60 03 --set8 FFFA61 04 --set8 FFFA62 05 --set8 FFFA63 01 --set8 FFFA64 00 --set8 FFFA65 02 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 03 --set8 FFFA6B 06 --setreg A0 FFD900 --setreg D6 6
 * @sweep FFFF00 0 0 --set8 FFD949 00 --set8 FFFA60 03 --set8 FFFA61 04 --set8 FFFA62 05 --set8 FFFA63 01 --set8 FFFA64 00 --set8 FFFA65 02 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 06 --set8 FFFA6B 00 --setreg A0 FFD900 --setreg D6 6
 * @sweep FFFF00 0 0 --set8 FFD949 00 --set8 FFFA60 03 --set8 FFFA61 04 --set8 FFFA62 05 --set8 FFFA63 01 --set8 FFFA64 00 --set8 FFFA65 02 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 03 --set8 FFFA6B 06 --setreg A0 FFD900 --setreg D6 7
 * @sweep FFFF00 0 0 --set8 FFD949 00 --set8 FFFA60 03 --set8 FFFA61 04 --set8 FFFA62 05 --set8 FFFA63 01 --set8 FFFA64 00 --set8 FFFA65 02 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 06 --set8 FFFA6B 00 --setreg A0 FFD900 --setreg D6 7
 * @mutant s/0x12Cu/0x12Du/
 * @mutant s/? 0x2000u : 0x4000u/? 0x2000u : 0x6000u/
 * @mutant s/(colours \& 0x80u) != 0u ||/false ||/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_enemy_tile(in->a[0], (uint16_t)in->d[6]) == (ref->end.d[1] & 0xFFFFu);
}

SOR1_PARITY_ENTRY(0x009406u, call, "sor1_enemy_tile", 0u)
