/*
 * $0093CE sor1_enemy_strength: the enemy A0, its kind D6. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD949 01 --set8 FFFFC6 00 --set8 FFFFC7 03 --setreg A0 FFD900 --setreg D6 0
 * @sweep FFFF00 0 0 --set8 FFD949 01 --set8 FFFFC6 00 --set8 FFFFC7 02 --setreg A0 FFD900 --setreg D6 0
 * @sweep FFFF00 0 0 --set8 FFD949 01 --set8 FFFFC6 00 --set8 FFFFC7 03 --setreg A0 FFD900 --setreg D6 1
 * @sweep FFFF00 0 0 --set8 FFD949 01 --set8 FFFFC6 00 --set8 FFFFC7 02 --setreg A0 FFD900 --setreg D6 1
 * @sweep FFFF00 0 0 --set8 FFD949 01 --set8 FFFFC6 00 --set8 FFFFC7 03 --setreg A0 FFD900 --setreg D6 2
 * @sweep FFFF00 0 0 --set8 FFD949 01 --set8 FFFFC6 00 --set8 FFFFC7 02 --setreg A0 FFD900 --setreg D6 2
 * @sweep FFFF00 0 0 --set8 FFD949 01 --set8 FFFFC6 00 --set8 FFFFC7 03 --setreg A0 FFD900 --setreg D6 3
 * @sweep FFFF00 0 0 --set8 FFD949 01 --set8 FFFFC6 00 --set8 FFFFC7 02 --setreg A0 FFD900 --setreg D6 3
 * @sweep FFFF00 0 0 --set8 FFD949 01 --set8 FFFFC6 00 --set8 FFFFC7 03 --setreg A0 FFD900 --setreg D6 4
 * @sweep FFFF00 0 0 --set8 FFD949 01 --set8 FFFFC6 00 --set8 FFFFC7 02 --setreg A0 FFD900 --setreg D6 4
 * @sweep FFFF00 0 0 --set8 FFD949 01 --set8 FFFFC6 00 --set8 FFFFC7 03 --setreg A0 FFD900 --setreg D6 5
 * @sweep FFFF00 0 0 --set8 FFD949 01 --set8 FFFFC6 00 --set8 FFFFC7 02 --setreg A0 FFD900 --setreg D6 5
 * @sweep FFFF00 0 0 --set8 FFD949 01 --set8 FFFFC6 00 --set8 FFFFC7 03 --setreg A0 FFD900 --setreg D6 6
 * @sweep FFFF00 0 0 --set8 FFD949 01 --set8 FFFFC6 00 --set8 FFFFC7 02 --setreg A0 FFD900 --setreg D6 6
 * @sweep FFFF00 0 0 --set8 FFD949 01 --set8 FFFFC6 00 --set8 FFFFC7 03 --setreg A0 FFD900 --setreg D6 7
 * @sweep FFFF00 0 0 --set8 FFD949 01 --set8 FFFFC6 00 --set8 FFFFC7 02 --setreg A0 FFD900 --setreg D6 7
 * @mutant s/== 3u ? 4u/>= 2u ? 4u/
 * @mutant s/== 3u ? 4u/== 3u ? 3u/
 * @mutant s/row\[3\] + more/row[2] + more/
 * @mutant s/0x38u, row\[0\]/0x38u, (uint8_t)(row[0] + more)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_enemy_strength(in->a[0], (uint16_t)in->d[6]);
    return true;
}

SOR1_PARITY_ENTRY(0x0093CEu, call, "sor1_enemy_strength", 0u)
