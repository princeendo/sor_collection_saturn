/*
 * $0138F6 sor2_kind26_hold_end_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $012948), which reads no register it leaves.
 * The throw's sound request $022E can read the Z80 or YM bus, which no
 * replay answers (@unreplayable): 2 of the route's 12 calls. Forced,
 * the throw never replays, so the throw path ($013926-$013952) has no
 * check; the sweeps and mutants cover the count down and standing.
 *
 * @unreplayable
 * @route 2p-ms-air
 * @from 64200
 * @every 1
 * @sweep D0 -1 1
 * @sweep FFFC22 0 0 --set8 D0 00 --set8 D1 01 --set8 49 00 --set8 CF 05
 * @mutant s/sor2_w16(self + OBJ_10, 0xFFFFu);//
 * @mutant s/if (wait != 0u) return;/if (wait != 1u) return;/
 * @mutant s/sor2_w16(self + OBJ_MOVE, 0u);//
 * @mutant s/| 0x80u) \& ~0x30u)/| 0x00u) \& ~0x30u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind26_hold_end_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x0138F6u, call, "sor2_kind26_hold_end_state", 2u)
