/*
 * $007A7A sor2_time_out_knock: the player in A2. Its callers ($0079D2,
 * $0079EA) read only A2 afterwards, which it keeps; work RAM is compared.
 *
 * @route 1p-brawl
 * @from 51900
 * @every 1
 * @mutant s/sor2_w16(self + OBJ_WAIT, 3u);/sor2_w16(self + OBJ_WAIT, 2u);/
 * @mutant s/sor2_w32(self + OBJ_SPEED_Y, 0xFFFAC400u);/sor2_w32(self + OBJ_SPEED_Y, 0xFFFAD400u);/
 * @mutant s/sor2_w8(self + OBJ_HOLD, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_time_out_knock(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x007A7Au, call, "sor2_time_out_knock", 2u)
