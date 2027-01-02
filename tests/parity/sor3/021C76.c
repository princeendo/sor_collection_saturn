/*
 * Callers read: D0 in $021DA6, and there D1 at $021E1C and $021E24 if $0219F4 found nobody. D2, which
 * $021CA4 changes, would be read at $0182A2 only if nobody was found there too.
 * @returns D0.w D1.w D3.w
 * @try FFF65E.w=100 A0+40.w=F0..110/10 FFF660.w=100 A0+44.w=F0..110/10 FFF515.b=0..1
 * @try FFF65E.w=8000 A0+40.w=1 FFF660.w=1 A0+44.w=8001 FFF515.b=0..1
 * @mutant seen->y = sor3_r16(MARK_Y) => seen->y = sor3_r16(MARK_X)
 * @mutant sor3_r16(MARK_X) => sor3_r16(MARK_X) + 1u
 */
#include "sor3_b029.h"
#include "sor3_spec.h"

SOR3_SPEC(021C76) {
    sor3_seen_t seen = {0};
    return sor3_way_to_mark_21c76(in->a[0], &seen) == (uint16_t)ref->end.d[0] && seen.way == (uint16_t)ref->end.d[1] &&
           seen.y == (uint16_t)ref->end.d[3];
}
