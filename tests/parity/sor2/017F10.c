/*
 * $017F10 sor2_kind34_slide: enemy kind $22 in A2, from its state table
 * (the pass reads nothing it leaves); work RAM is compared.
 *
 * @every 1
 * @from 42500
 * @sweep FFFC22 0 0 --or8 1E 01 --or8 48 01 --max 32
 * @sweep 0E 0 1 --max 32
 * @mutant s/0x5000u/0x4000u/
 * @mutant s/OBJ_FRAME_END) \& 1u) != 0u/OBJ_FRAME_END) \& 2u) != 0u/
 * @mutant s/OBJ_FACING) \& 1u) != 0u/OBJ_FACING) \& 1u) == 0u/
 * @mutant s/\& ~0x40u/\& ~0x20u/
 * @mutant s/OBJ_FLAGS_48) \& ~0x01u/OBJ_FLAGS_48) \& ~0x02u/
 * @mutant s/? 0u : slower/? 1u : slower/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind34_slide(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x017F10u, call, "sor2_kind34_slide", 2u)
