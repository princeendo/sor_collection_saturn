/*
 * $01A624 sor2_kind32_lift_held: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $0199C0 state $2A), which reads no register
 * it leaves.
 *
 * @route 1p-brawl
 * @from 28500
 * @every 1
 * @sweep 5E -8 8 --set8 5E FE --set8 5F 8E --max 16
 * @mutant s/LIFT_HELD_STEP = 0x8000u/LIFT_HELD_STEP = 0x7000u/
 * @mutant s/LIFT_HELD_TOP = -370;/LIFT_HELD_TOP = -369;/
 * @mutant s/STATE_LIFTED = 0x2Cu/STATE_LIFTED = 0x2Eu/
 * @mutant s/sor2_w32(held + OBJ_HEIGHT, sor2_r32(self + OBJ_HEIGHT));//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind32_lift_held(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01A624u, call, "sor2_kind32_lift_held", 2u)
