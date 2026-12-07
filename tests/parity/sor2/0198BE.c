/*
 * $0198BE sor2_kind30_slide_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, kind $1E's table $01907E), which reads no register
 * it leaves.
 *
 * @route 2p-ms-air
 * @from 71010
 * @every 1
 * @sweep FFFC22 0 0 --or8 49 40
 * @mutant s/vx - 0x7000u/vx - 0x6000u/
 * @mutant s/0x00030000u/0x00020000u/
 * @mutant s/sor2_w16(self + OBJ_MOVE, 7u);/sor2_w16(self + OBJ_MOVE, 6u);/
 * @mutant s/(n \& 0x8000u) == 0u/n != 0u/
 * @mutant s/f \& ~0x44u/f \& ~0x04u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind30_slide_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x0198BEu, call, "sor2_kind30_slide_state", 2u)
