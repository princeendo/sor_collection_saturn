/*
 * $014AD6 sor2_kind12_after_pick_up: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $014426 state $22), which reads no register
 * it leaves; work RAM is compared.
 *
 * @every 1
 * @from 107550
 * @sweep FFFC22 0 0 --or8 1E 01
 * @sweep 38 -2 2 --or8 1E 01 --max 32
 * @mutant s/== ITEM_KIND/!= ITEM_KIND/
 * @mutant s/OBJ_MOVE_D0, 7u/OBJ_MOVE_D0, 8u/
 * @mutant s/OBJ_STATE, 0x1Eu/OBJ_STATE, 0x1Cu/
 * @mutant s/sor2_w16(self + OBJ_STATE, 2u);/sor2_w16(self + OBJ_STATE, 4u);/
 * @mutant s/set_anim(self, 0x40u);/set_anim(self, 0x42u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind12_after_pick_up(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x014AD6u, call, "sor2_kind12_after_pick_up", 2u)
