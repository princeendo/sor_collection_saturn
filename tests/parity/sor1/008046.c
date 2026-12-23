/*
 * $008046 sor1_fill128_8046: the address A1 (left after the bytes), the value D1.
 *
 * @mutant s/{ return sor1_fill128(dst, value); }/{ return sor1_fill128(dst, value + 1u); }/
 * @mutant s/{ return sor1_fill128(dst, value); }/{ return sor1_fill128(dst, value) + 4u; }/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_fill128_8046(in->a[1], in->d[1]) == ref->end.a[1];
}

SOR1_PARITY_ENTRY(0x008046u, call, "sor1_fill128_8046", 0u)
