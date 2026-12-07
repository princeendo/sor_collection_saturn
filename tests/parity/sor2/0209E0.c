/*
 * $0209E0 sor2_kind58_fly_step: the enemy in A2. Its callers read no register it leaves.
 *
 * @from 40100
 * @every 2
 * @mutant s/if ((wait \& 0x8000u) != 0u) sor2_kind58_aim_throw(self);/if (wait == 0u) sor2_kind58_aim_throw(self);/
 * @mutant s/OBJ_SHADOW_Y) + sor2_r32(self + OBJ_SPEED_Y)/OBJ_SHADOW_Y) - sor2_r32(self + OBJ_SPEED_Y)/
 * @mutant s/OBJ_HEIGHT) + sor2_r32(self + OBJ_SPEED_Z)/OBJ_HEIGHT) + sor2_r32(self + OBJ_SPEED_X)/
 * @mutant s/    sor2_kind58_place_links(self);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind58_fly_step(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x0209E0u, call, "sor2_kind58_fly_step", 2u)
