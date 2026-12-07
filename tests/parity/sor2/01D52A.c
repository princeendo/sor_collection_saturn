/*
 * $01D52A sor2_kind14_release: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $01C110 state $46), which reads no register
 * it leaves; work RAM is compared.
 *
 * @every 1
 * @from 20800
 * @sweep FFFC22 0 0 --or8 1E 01
 * @sweep 38 -2 2 --or8 1E 01 --max 32
 * @mutant s/!= HELD_KEEP/== HELD_KEEP/
 * @mutant s/sor2_w16(self + OBJ_STATE, 2u);/sor2_w16(self + OBJ_STATE, 4u);/
 * @mutant s/set_anim(self, 0x00u);/set_anim(self, 0x02u);/
 * @mutant s/flip_facing(self);$/(void)0;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind14_release(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01D52Au, call, "sor2_kind14_release", 2u)
