/*
 * $01A722 sor2_kind20_fall: the enemy in A2, from kind $20's state table
 * (the pass reads nothing it leaves); work RAM is compared.
 *
 * @route 1p-brawl
 * @from 28570
 * @every 1
 * @sweep 1E 0 0 --set8 1E 01
 * @mutant s/drop - FALL_STEP/drop + FALL_STEP/
 * @mutant s/FALL_STEP = 0x3000u/FALL_STEP = 0x2000u/
 * @mutant s/OBJ_OFFSET_Y) \& 0x8000u) == 0u)/OBJ_OFFSET_Y) \& 0x8000u) != 0u)/
 * @mutant s/OBJ_STATE, 0x32u)/OBJ_STATE, 0x30u)/
 * @mutant s/OBJ_D0, 0xF0u)/OBJ_D0, 0xE0u)/
 * @mutant s/OBJ_ANIM_LO) ^ 1u)/OBJ_ANIM_LO) ^ 0u)/
 * @mutant s/sor2_w32(self + OBJ_C0, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind20_fall(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01A722u, call, "sor2_kind20_fall", 2u)
