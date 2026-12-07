/*
 * $018B7C sor2_kind1a_swing_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $0184D2 state $1A), which reads no register
 * it leaves; work RAM and the sound requests are compared.
 *
 * @from 32400
 * @every 1
 * @unreplayable
 * @mutant s/SWING_FRAME = 0x0Au/SWING_FRAME = 0x0Bu/
 * @mutant s/SWING_SOUND = 0x043Au/SWING_SOUND = 0x043Bu/
 * @mutant s/sor2_w16(self + OBJ_STATE, 2u);/sor2_w16(self + OBJ_STATE, 4u);/
 * @mutant s/sor2_r16(self + OBJ_ANIM_16) == 1u/sor2_r16(self + OBJ_ANIM_16) == 2u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind1a_swing_state(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x018B7Cu, call, "sor2_kind1a_swing_state", 2u)
