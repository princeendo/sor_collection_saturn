/*
 * $01BD34 sor2_kind16_leap: the enemy in A2, from the enemy dispatcher
 * ($00DDE6, table $01A976 state $2C), which reads no register it leaves;
 * work RAM is compared. Sweeps: the height reaching exactly 0 (Z speed
 * and height 0), and in the air (height $FFF0xxxx, no Z speed) X moved
 * across the reach test's limit. No capture reaches dx = $50 exactly with
 * a player within 7 in depth, so the limit's mutant is $60, not $4F.
 *
 * @every 2
 * @from 33850
 * @sweep FFFC22 0 0 --set8 2E 00 --set8 2F 00 --set8 30 00 --set8 31 00 --set8 5E 00 --set8 5F 00 --set8 60 00 --set8 61 00 --max 32
 * @sweep 20 -112 112 --set8 2E 00 --set8 2F 00 --set8 30 00 --set8 31 00 --set8 5E FF --set8 5F F0 --max 48
 * @mutant s/vz + 0x6000u/vz + 0x5000u/
 * @mutant s/(int32_t)y >= 0/(int32_t)y > 0/
 * @mutant s/t.dy > 7u/t.dy > 8u/
 * @mutant s/t.dx > 0x50u/t.dx > 0x60u/
 * @mutant s/OBJ_STATE, 0x30u/OBJ_STATE, 0x32u/
 * @mutant s/set_anim(self, 0x06u);/set_anim(self, 0x04u);/
 * @mutant s/sor2_w32(self + OBJ_SPEED_X, sor2_r32(self + OBJ_SPEED_2A));//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind16_leap(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01BD34u, call, "sor2_kind16_leap", 2u)
