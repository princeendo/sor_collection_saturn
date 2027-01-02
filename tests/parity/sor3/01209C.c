/*
 * Callers read: $011F76, which swaps D0 at $011FBA, so its upper half becomes a fraction; $012076 and
 * $012176 set D0 anew.
 * @returns D0
 * @try A0+5A.b=0..FF/DF A0+E.w=FFFF A0+58.b=FF
 * @try A0+5A.b=20 A0+C.w=6A..8A/2 A0+E.w=FFFE
 * @mutant & 0xDFu) => & 0xEFu)
 * @mutant & 1u) | 2u => & 2u) | 2u
 * @mutant 0x10600300u => 0x10400300u
 */
#include "sor3_b026.h"
#include "sor3_spec.h"

SOR3_SPEC(01209C) {
    uint32_t request = 0u;
    const unsigned skip = sor3_thing_break_1209c(in->a[0], &request);
    if (skip != sor3_spec_dropped()) return false;
    return skip != 0u || ref->end.d[0] == request;
}
