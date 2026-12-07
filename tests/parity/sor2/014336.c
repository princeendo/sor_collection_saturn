/*
 * $014336 sor2_kind8_step_down_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $013A5A), which reads no register it leaves.
 *
 * @from 26600
 * @every 1
 * @sweep 18 -2 2
 * @sweep 16 -1 1 --set8 18 00 --set8 19 02
 * @mutant s/STEP_Y = 0x10u/STEP_Y = 0x08u/
 * @mutant s/OBJ_FRAME) == 2u/OBJ_FRAME) == 1u/
 * @mutant s/OBJ_ANIM_16) == 1u/OBJ_ANIM_16) != 0u/
 * @mutant s/set8(self + OBJ_FLAGS_DE, 0x10u);//
 * @mutant s/set8(self + OBJ_FLAGS_49, 0x80u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind8_step_down_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x014336u, call, "sor2_kind8_step_down_state", 2u)
