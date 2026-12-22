/*
 * $010408 sor1_fill16: D1 to A1. The address after is not compared.
 *
 * @sweep FFFF00 0 0  --setreg D1 12345678
 * @mutant s/dst + 4u, value/dst + 8u, value/
 * @mutant s/    sor1_w32(dst, value);/    ;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_fill16(in->a[1], in->d[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x010408u, call, "sor1_fill16", 0u)
