/*
 * $012796 sor2_kind24_jump_step: the enemy in A2 (its callers test +$5E
 * and read no register it leaves); work RAM is compared.
 *
 * @from 76260
 * @every 1
 * @mutant s/rise + GRAVITY/rise - GRAVITY/
 * @mutant s/GRAVITY = 0x4000u/GRAVITY = 0x8000u/
 * @mutant s/OBJ_SPEED_Y, sor2_r32(self + OBJ_SPEED_2E)/OBJ_SPEED_Y, sor2_r32(self + OBJ_SPEED_2A)/
 * @mutant s/OBJ_HEIGHT) + rise/OBJ_HEIGHT) - rise/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind24_jump_step(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x012796u, call, "sor2_kind24_jump_step", 2u)
