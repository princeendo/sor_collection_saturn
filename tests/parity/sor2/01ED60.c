/*
 * $01ED60 sor2_kind48_move_up: the enemy in A2, from the enemy dispatcher
 * ($00DDE6, table $01E674 state $1E), which reads no register it leaves.
 * The throw at $01EDE4 ($01EE12) is outside every route.
 *
 * @from 126100
 * @every 1
 * @sweep 1E 0 0 --or8 1E 01 --max 16
 * @mutant s/NEW_SLOT_CMD = 0x9Cu/NEW_SLOT_CMD = 0x9Du/
 * @mutant s/NEW_Y_STEP = 0x00100000u/NEW_Y_STEP = 0x00110000u/
 * @mutant s/NEW_TAG = 0x0550u/NEW_TAG = 0x0551u/
 * @mutant s/OBJ_WORDS = 0x80u/OBJ_WORDS = 0x7Fu/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0u);//
 * @mutant s/| 0x10u));/));/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind48_move_up(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01ED60u, call, "sor2_kind48_move_up", 2u)
