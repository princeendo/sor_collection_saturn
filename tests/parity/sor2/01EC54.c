/*
 * $01EC54 sor2_kind48_land: enemy kind $30 in A2, from its state table
 * (the pass reads nothing it leaves); work RAM is compared. The one
 * capture at the animation's end (sound $010E) is reference unsupported
 * (the driver reads the Z80 bus), so it is skipped (@unreplayable) and
 * the end path has no check; a sweep to it is all unsupported.
 *
 * @every 1
 * @unreplayable
 * @from 124600
 * @mutant s/OBJ_FRAME_END) \& 1u) != 0u/OBJ_FRAME_END) \& 1u) == 0u/
 * @mutant s/| 0x10u));/| 0x20u));/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind48_land(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01EC54u, call, "sor2_kind48_land", 2u)
