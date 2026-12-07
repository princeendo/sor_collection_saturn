/*
 * $01FCBC sor2_kind32_hold: the enemy in A2, from the enemy dispatcher
 * ($00DDE6, table $01F626 state $1A), which reads no register it leaves;
 * work RAM is compared. The route calls it 10 times; the sweeps let go
 * (+$49 bit 5 clear) and bring the count +$D0 to its end or keep it
 * counting.
 *
 * @every 1
 * @from 125000
 * @sweep FFFC22 0 0 --set8 49 10 --set8 CE 12 --set8 CF 34
 * @sweep FFFC22 0 0 --set8 D0 00 --set8 D1 01
 * @sweep FFFC22 0 0 --set8 D0 00 --set8 D1 05
 * @mutant s/OBJ_MOVE_D0) - 1u)/OBJ_MOVE_D0) - 2u)/
 * @mutant s/OBJ_MOVE_D0, 3u/OBJ_MOVE_D0, 4u/
 * @mutant s/set_anim(self, 0x3Au);/set_anim(self, 0x3Cu);/
 * @mutant s/OBJ_STATE, 0x2Au/OBJ_STATE, 0x2Cu/
 * @mutant s/(f | 0x80u) \& ~0x30u/(f | 0x80u) \& ~0x20u/
 * @mutant s/sor2_w16(self + OBJ_MOVE, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind32_hold(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01FCBCu, call, "sor2_kind32_hold", 2u)
