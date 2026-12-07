/*
 * $01BF84 sor2_kind22_trail: the enemy in A2, from the enemy dispatcher
 * ($00DDE6, table $01A976 state $36), which reads no register it leaves.
 *
 * @from 97900
 * @every 1
 * @sweep 0E 0 1 --max 16
 * @sweep 50 0 0 --set8 50 00 --set8 51 00 --max 16
 * @mutant s/sor2_w16(self + OBJ_X_PREV, sor2_r16(leader + OBJ_X));/sor2_w16(self + OBJ_X_PREV, sor2_r16(leader + OBJ_Y));/
 * @mutant s/sor2_w16(self + OBJ_Y_LAST, sor2_r16(self + OBJ_Y_PREV));//
 * @mutant s/\& 0xFFFEu) | facing/\& 0xFFFFu) | facing/
 * @mutant s/sor2_w8(self + OBJ_SLOT_CMD, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind22_trail(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01BF84u, call, "sor2_kind22_trail", 2u)
