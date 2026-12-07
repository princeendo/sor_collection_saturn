/*
 * $0204D0 sor2_kind50_dash: enemy kind $32 in A2, from its state table
 * (the pass reads nothing it leaves); work RAM is compared.
 *
 * @route 1p-brawl
 * @every 1
 * @from 154700
 * @sweep 18 -2 2 --max 32
 * @sweep 0E 0 1 --set8 18 00 --set8 19 02 --max 32
 * @sweep FFFC22 0 0 --set8 18 00 --set8 19 02 --set8 2A 00 --set8 AA FF --max 32
 * @sweep FFFC22 0 0 --or8 1E 01 --max 32
 * @mutant s/OBJ_FRAME) != 2u/OBJ_FRAME) != 3u/
 * @mutant s/0x00200000u/0x00100000u/
 * @mutant s/OBJ_LOOP, 1u/OBJ_LOOP, 2u/
 * @mutant s/OBJ_FACING) \& 1u) == 0u/OBJ_FACING) \& 1u) != 0u/
 * @mutant s/if ((v \& 0x80000000u) != 0u)/if ((v \& 0x80000000u) == 0u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind50_dash(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x0204D0u, call, "sor2_kind50_dash", 2u)
