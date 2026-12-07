/*
 * $018364 sor2_kind34_fall: the enemy in A2. The dispatcher reads no register it leaves;
 * work RAM is compared.
 *
 * @every 1
 * @from 42100
 * @sweep AA 1 1
 * @mutant s/vz + GRAVITY/vz + 0x00002000u/
 * @mutant s/0x001Au));/0x0018u));/
 * @mutant s/0x0036u/0x0034u/
 * @mutant s/sor2_w32(self + OBJ_MOVE_Y, sor2_r32(self + OBJ_SPEED_Y));//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind34_fall(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x018364u, call, "sor2_kind34_fall", 2u)
