/*
 * $014C98 sor2_kind12_dash_state: the enemy in A2 and the pass's D3.B,
 * from the enemy dispatcher ($00DDE6, table $014426 state $1C), which reads
 * no register it leaves; work RAM is compared. Sweeps: frame +$18 = 4 with
 * +$16 = 0 and 1 (the dash speed), facing either way; the animation's end
 * (it stands).
 *
 * @every 1
 * @nohold-every 3
 * @sweep 16 0 1 --set8 18 00 --set8 19 04 --set8 16 00 --set8 17 00 --set8 1E 00
 * @sweep 16 1 1 --set8 18 00 --set8 19 04 --set8 16 00 --set8 17 00 --set8 1E 00 --or8 0F 01
 * @sweep 1E 0 0 --or8 1E 01
 * @mutant s/0xFFA80000u/0xFFA00000u/
 * @mutant s/sor2_r16(self + OBJ_FRAME) == 4u \&\& sor2_r16(self + OBJ_ANIM_16) == 1u/sor2_r16(self + OBJ_FRAME) == 4u/
 * @mutant s/sor2_w32(self + OBJ_SPEED_X, (uint32_t)(0u - sor2_r32(self + OBJ_SPEED_X)));/(void)0;/
 * @mutant s/sor2_w16(self + OBJ_STATE, 2u);/sor2_w16(self + OBJ_STATE, 4u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind12_dash_state(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x014C98u, call, "sor2_kind12_dash_state", 2u)
