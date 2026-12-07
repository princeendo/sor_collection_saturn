/*
 * $018000 sor2_kind22_air: kind $22 in A2, from $017FFA and $018046,
 * which read no register it leaves; work RAM is compared.
 *
 * @every 1
 * @from 42900
 * @sweep 5E -8 8 --max 64
 * @mutant s/(int32_t)y < 0) return;/(int32_t)y <= 0) return;/
 * @mutant s/OBJ_STATE, 0x22u/OBJ_STATE, 0x24u/
 * @mutant s/sor2_w32(self + OBJ_SPEED_Y, sor2_r32(self + OBJ_SPEED_AA));//
 * @mutant s/set_anim(self, 0x1Au);/set_anim(self, 0x1Cu);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind22_air(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x018000u, call, "sor2_kind22_air", 2u)
