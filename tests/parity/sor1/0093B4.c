/*
 * $0093B4 sor1_enemy_39: the enemy A0, its kind D6. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD949 00 --setreg A0 FFD900 --setreg D6 0
 * @sweep FFFF00 0 0 --set8 FFD949 02 --setreg A0 FFD900 --setreg D6 0
 * @sweep FFFF00 0 0 --set8 FFD949 00 --setreg A0 FFD900 --setreg D6 1
 * @sweep FFFF00 0 0 --set8 FFD949 02 --setreg A0 FFD900 --setreg D6 1
 * @sweep FFFF00 0 0 --set8 FFD949 00 --setreg A0 FFD900 --setreg D6 2
 * @sweep FFFF00 0 0 --set8 FFD949 02 --setreg A0 FFD900 --setreg D6 2
 * @sweep FFFF00 0 0 --set8 FFD949 00 --setreg A0 FFD900 --setreg D6 3
 * @sweep FFFF00 0 0 --set8 FFD949 02 --setreg A0 FFD900 --setreg D6 3
 * @sweep FFFF00 0 0 --set8 FFD949 00 --setreg A0 FFD900 --setreg D6 4
 * @sweep FFFF00 0 0 --set8 FFD949 02 --setreg A0 FFD900 --setreg D6 4
 * @sweep FFFF00 0 0 --set8 FFD949 00 --setreg A0 FFD900 --setreg D6 5
 * @sweep FFFF00 0 0 --set8 FFD949 02 --setreg A0 FFD900 --setreg D6 5
 * @sweep FFFF00 0 0 --set8 FFD949 00 --setreg A0 FFD900 --setreg D6 6
 * @sweep FFFF00 0 0 --set8 FFD949 02 --setreg A0 FFD900 --setreg D6 6
 * @sweep FFFF00 0 0 --set8 FFD949 00 --setreg A0 FFD900 --setreg D6 7
 * @sweep FFFF00 0 0 --set8 FFD949 02 --setreg A0 FFD900 --setreg D6 7
 * @mutant s/kind \* 3u/kind * 2u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_enemy_39(in->a[0], (uint16_t)in->d[6]);
    return true;
}

SOR1_PARITY_ENTRY(0x0093B4u, call, "sor1_enemy_39", 0u)
