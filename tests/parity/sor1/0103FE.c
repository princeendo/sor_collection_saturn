/*
 * $0103FE sor1_fill36: the address A1, the value D1. No result.
 *
 * @sweep FFFF00 0 0  --setreg A1 FFFFD800 --setreg D1 12345678
 * @mutant s/dst + 4u, value/dst + 8u, value/
 * @mutant s/^    sor1_w32(dst, value);$//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_fill36(in->a[1], in->d[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x0103FEu, call, "sor1_fill36", 0u)
