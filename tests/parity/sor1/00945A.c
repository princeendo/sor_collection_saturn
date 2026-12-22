/*
 * $00945A sor1_enemy_reach: the enemy A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD941 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD941 19 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD941 A7 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD941 7A --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD941 95 --setreg A0 FFD900
 * @mutant s/(int16_t)(int8_t)sor1/(int16_t)(uint8_t)sor1/
 * @mutant s/digits >> 4/digits >> 3/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_enemy_reach(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00945Au, call, "sor1_enemy_reach", 0u)
