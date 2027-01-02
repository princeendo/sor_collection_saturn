/*
 * Callers read: $02C800 tests D1, always $FFFF, if the second copy found no free slot.
 * @returns D1.w
 * @try A2+5B.b=0..1 A0+5B.b=FE..FF A0+DE.b=0 A0+5C.w=1 A0+E.w=20..21
 * @mutant 0xFEu => 0xFCu
 * @mutant sor3_shadow_start_2c148(object, copy); =>
 */
#include "sor3_b031.h"
#include "sor3_spec.h"

SOR3_SPEC(02C924) {
    sor3_copy_start_2c580(in->a[0], in->a[2]);
    return (ref->end.d[1] & 0xFFFFu) == 0xFFFFu;
}
