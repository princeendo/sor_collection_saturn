/*
 * $019972 sor2_kind30_hop: the enemy in A2. The dispatcher reads no register it leaves;
 * work RAM is compared.
 *
 * @every 1
 * @from 68400
 * @sweep D0 1 1 --or8 1E 01
 * @mutant s/sor2_r16(self + OBJ_FRAME) != 2u/sor2_r16(self + OBJ_FRAME) != 3u/
 * @mutant s/vz + GRAVITY/vz + 0x00002000u/
 * @mutant s/sor2_w16(self + OBJ_ANIM_TIME, 0x0001u);//
 * @mutant s/sor2_w16(self + OBJ_COUNT_D0, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind30_hop(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x019972u, call, "sor2_kind30_hop", 2u)
