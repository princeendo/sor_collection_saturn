/*
 * $01A314 sor2_kind20_step_to_goal: the enemy in A2, from kind $20's
 * state table (the pass reads nothing it leaves); work RAM is compared.
 *
 * @from 25080
 * @every 1
 * @sweep AA -4 4 --max 64
 * @mutant s/goal < y/goal > y/
 * @mutant s/SOUND_LAND = 0x043Bu/SOUND_LAND = 0x043Cu/
 * @mutant s/OBJ_SPEED_X, 1u)/OBJ_SPEED_X, 2u)/
 * @mutant s/(goal - 1u)/(goal + 1u)/
 * @mutant s/(y - 1u)/(y - 2u)/
 * @mutant s/0x36u))/0x34u))/
 * @mutant s/OBJ_ANIM_LO) \& 1u) != 0u) sor2_w32/OBJ_ANIM_LO) \& 1u) == 0u) sor2_w32/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind20_step_to_goal(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01A314u, call, "sor2_kind20_step_to_goal", 2u)
