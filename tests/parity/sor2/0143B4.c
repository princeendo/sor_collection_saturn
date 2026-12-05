/*
 * $0143B4 sor2_kind8_drop_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $013A5A state $2A), which reads no register
 * it leaves. $013AB2 and $01438E also jump here.
 *
 * @every 1
 * @mutant s/set_anim(self, 0x40u);/set_anim(self, 0x42u);/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x20u);/sor2_w16(self + OBJ_STATE, 0x22u);/
 * @mutant s/OBJ_TAG) \& ~0x80u/OBJ_TAG) \& ~0x00u/
 * @mutant s/sor2_w32(self + OBJ_SPEED_X, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind8_drop_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x0143B4u, call, "sor2_kind8_drop_state", 2u)
