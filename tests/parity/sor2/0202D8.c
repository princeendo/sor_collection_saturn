/*
 * $0202D8 sor2_kind32_hold_then_lift: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $01F626 state $2A), which reads no register
 * it leaves; work RAM and the sound requests are compared.
 *
 * @from 125000
 * @every 1
 * @unreplayable
 * @sweep D0 0 0 --set8 4A 00 --or8 1E 01 --set8 D0 00 --set8 D1 01
 * @sweep D0 0 0 --set8 4A 02
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x2Cu);/sor2_w16(self + OBJ_STATE, 0x2Eu);/
 * @mutant s/sor2_w16(self + OBJ_HEIGHT, 0xFFC0u);/sor2_w16(self + OBJ_HEIGHT, 0xFFB0u);/
 * @mutant s/set_anim(obj, 0x0Eu);/set_anim(obj, 0x0Cu);/
 * @mutant s/(freeze - 1u)/(freeze - 2u)/
 * @mutant s/sor2_r32(obj + OBJ_X) - sor2_r32(self + OBJ_X)/sor2_r32(self + OBJ_X) - sor2_r32(obj + OBJ_X)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind32_hold_then_lift(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x0202D8u, call, "sor2_kind32_hold_then_lift", 2u)
