/*
 * $013180 sor2_kind38_hit: the enemy in A2, from the enemy dispatcher
 * ($00DDE6, table $012948 state 4), which reads no register it leaves.
 * Sound $022E is a $02xx request.
 * Its $02xx sound requests take the Z80 bus in the driver: those
 * captures do not replay (@unreplayable). The turn on the hitter (+$C6
 * at 1 or 0) ends in sound $022E, so no replay finishes it: that path
 * has no check.
 *
 * @from 60700
 * @unreplayable
 * @every 1
 * @sweep C8 -1 1 --max 32
 * @sweep C8 1 1 --set8 C3 01 --set8 C6 05 --max 32
 * @sweep 1E 0 0 --or8 1E 01 --max 32
 * @sweep 48 0 0 --or8 48 80 --max 16
 * @mutant s/sor2_w8(self + OBJ_HITS, (uint8_t)(hits - 1u));//
 * @mutant s/sor2_w8(self + OBJ_C3, 0u);//
 * @mutant s/count = bit == 0u;/count = bit != 0u;/
 * @mutant s/sor2_w8(self + OBJ_HITTER_49, 0u);//
 * @mutant s/STATE_DOWN = 0x0Cu/STATE_DOWN = 0x0Eu/
 * @mutant s/sor2_w16(self + OBJ_WAIT, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind38_hit(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x013180u, call, "sor2_kind38_hit", 2u)
