/*
 * $00E508 sor2_count_enemies: $00E508: no register inputs; its callers
 * read the count from D0.
 *
 * @every 27
 * @sweep FFF100 0 0 --set8 FFF101 01 --set8 FFF601 01
 * @sweep FFF100 0 0 --set8 FFF100 00 --set8 FFF101 00
 * @sweep FFF300 -2 2
 * @mutant s/!= 0u) count++;/== 0u) count++;/
 * @mutant s/ENEMY_COUNT = 6u/ENEMY_COUNT = 5u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    return sor2_count_enemies() == (uint16_t)ref->end.d[0];
}

SOR2_PARITY_ENTRY(0x00E508u, call, "sor2_count_enemies", 5u)
