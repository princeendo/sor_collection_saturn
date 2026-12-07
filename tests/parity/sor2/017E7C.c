/*
 * $017E7C sor2_kind34_state04: the enemy in A2, from the enemy dispatcher
 * ($00DDE6, table $01751C state 4), which reads no register it leaves.
 *
 * @from 42600
 * @every 1
 * @sweep C0 0 0 --set8 C0 00 --max 32
 * @sweep 1E 0 0 --or8 1E 01 --max 32
 * @sweep 48 0 0 --or8 48 80 --max 16
 * @sweep 0E 0 1 --set8 0E 00 --set8 0F 12 --or8 49 10 --max 16
 * @mutant s/RISE_SPEED = 0x00030000u/RISE_SPEED = 0x00020000u/
 * @mutant s/STATE_RISE = 0x24u/STATE_RISE = 0x26u/
 * @mutant s/ANIM_HOLD_FROM = 0x12u/ANIM_HOLD_FROM = 0x14u/
 * @mutant s/sor2_w8(self + OBJ_ARMED, 0u);//
 * @mutant s/STATE_DOWN = 0x0Cu/STATE_DOWN = 0x0Eu/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind34_state04(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x017E7Cu, call, "sor2_kind34_state04", 2u)
