/*
 * $01BA82 sor2_kind22_turn: enemy kind $16 in A2, from its state table
 * (the pass reads nothing it leaves); work RAM is compared.
 *
 * @every 1
 * @from 41900
 * @sweep FFFC22 0 0 --or8 1E 01 --max 32
 * @sweep FFFC22 0 0 --or8 49 80 --set8 1E 00 --max 32
 * @sweep FFFC22 0 0 --or8 49 B0 --or8 1E 01 --or8 DE 01 --max 32
 * @mutant s/\& ~0x80u));/\& ~0x40u));/
 * @mutant s/if ((sor2_r8(self + OBJ_FRAME_END) \& 1u) == 0u) return;/if ((sor2_r8(self + OBJ_FRAME_END) \& 2u) == 0u) return;/
 * @mutant s/OBJ_COUNT_50, 0x1Eu/OBJ_COUNT_50, 0x1Fu/
 * @mutant s/\^ 1u/^ 0u/
 * @mutant s/\& ~0x30u/\& ~0x10u/
 * @mutant s/\& ~0x01u/\& ~0x02u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind22_turn(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01BA82u, call, "sor2_kind22_turn", 2u)
