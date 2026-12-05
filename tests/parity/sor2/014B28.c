/*
 * $014B28 sor2_kind12_lift_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $014426 state $1A), which reads no register
 * it leaves.
 *
 * @every 1
 * @mutant s/sor2_random_below(0x1Eu) + 4u/sor2_random_below(0x1Eu) + 5u/
 * @mutant s/frame == 3u/frame == 4u/
 * @mutant s/0xFFC10000u/0xFFC20000u/
 * @mutant s/(int32_t)y < (int32_t)0xFFC30000u/(int32_t)y < (int32_t)0xFFB00000u/
 * @mutant s/clr8(obj + OBJ_VISIBLE, 0x10u);//
 * @mutant s/sor2_w16(self + OBJ_ANIM_16, 1u);//
 * @mutant s/sor2_w8(self + OBJ_LIFTING, 0xFFu);//
 * @mutant s/LIFT_SOUND = 0x0436u/LIFT_SOUND = 0x0437u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind12_lift_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x014B28u, call, "sor2_kind12_lift_state", 2u)
