/*
 * $01E230 sor2_kind2c_chain_swing_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $01D58E), which reads no register it leaves.
 * Sweeps step the angle +$D2 through 0 to $23 facing right and left
 * (animation $36, $37), and the reach +$D0 across $06E0 while it widens
 * (+$CE 0) and across $A0 while it narrows (+$CE 1, the chain freed).
 *
 * @from 110500
 * @every 1
 * @sweep D2 0 35 --set8 D2 00 --set8 D3 00 --set8 0E 00 --set8 0F 36
 * @sweep D2 0 35 --set8 D2 00 --set8 D3 00 --set8 0E 00 --set8 0F 37
 * @sweep D0 0 40 --step 4 --set8 D0 06 --set8 D1 C0 --set8 CE 00 --set8 CF 00
 * @sweep D0 0 40 --step 4 --set8 D0 00 --set8 D1 A0 --set8 CE 00 --set8 CF 01
 * @mutant s/ANGLE_COUNT = 0x24u/ANGLE_COUNT = 0x23u/
 * @mutant s/(left ? 1u : 0xFFFFu)/(left ? 0xFFFFu : 1u)/
 * @mutant s/REACH_STEP = 0x18u/REACH_STEP = 0x14u/
 * @mutant s/REACH_MAX = 0x06E0u/REACH_MAX = 0x06D0u/
 * @mutant s/REACH_MIN = 0x00A0u/REACH_MIN = 0x00B0u/
 * @mutant s/reach) >> 11/reach) >> 10/
 * @mutant s/reach) >> 10;/reach) >> 11;/
 * @mutant s/(uint16_t)(angle + 9u)/(uint16_t)(angle + 8u)/
 * @mutant s/X_OFFSET = 0x000B0000u/X_OFFSET = 0x000A0000u/
 * @mutant s/left ? X_OFFSET : 0u - X_OFFSET/X_OFFSET/
 * @mutant s/qy + qy, qx + qx)/qy, qx)/
 * @mutant s/(int32_t)dy >> 2/(int32_t)dy >> 1/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x0002u);//
 * @mutant s/sor2_chain_hit_probe(self, part);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind2c_chain_swing_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01E230u, call, "sor2_kind2c_chain_swing_state", 2u)
