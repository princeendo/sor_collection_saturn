/*
 * $0103F0 sor1_fill64: the address A1, the value D1. No result.
 *
 * @sweep FFFF00 0 0  --setreg A1 FFFFD800 --setreg D1 12345678
 * @mutant s/i < 64u; i += 32u) (void)/i < 32u; i += 32u) (void)/
 * @mutant s/dst + i, value/dst, value/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_fill64(in->a[1], in->d[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x0103F0u, call, "sor1_fill64", 0u)
