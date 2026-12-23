/*
 * $010400 sor1_fill32: the address A1, the value D1; the end A1.
 *
 * @sweep FFFF00 0 0 --setreg D1 12345678
 * @mutant s/dst + 16u/dst + 12u/
 * @mutant s/return dst + 32u/return dst + 28u/
 * @mutant s/sor1_fill16(dst, value)/sor1_fill16(dst, 0u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_fill32(in->a[1], in->d[1]) == ref->end.a[1];
}

SOR1_PARITY_ENTRY(0x010400u, call, "sor1_fill32", 0u)
