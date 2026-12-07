/*
 * $01D206 sor2_kind20_leap_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, kind $14's table $01C110), which reads no register
 * it leaves.
 *
 * @from 18970
 * @every 1
 * @mutant s/OBJ_FRAME) == 3u/OBJ_FRAME) == 2u/
 * @mutant s/vz + GRAVITY/vz + 0x2000u/
 * @mutant s/sor2_w16(self + OBJ_ANIM_STEP, 1u);//
 * @mutant s/if (last_frame(self)) stand(self);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind20_leap_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01D206u, call, "sor2_kind20_leap_state", 2u)
