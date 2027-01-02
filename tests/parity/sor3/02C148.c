/*
 * Callers read: $02BEE6 D1.w, which is always $FFFF here; the C returns nothing for it.
 * @try A0+DE.b=0..1 A0+5C.w=0..2 A0+E.w=FFFE..FFFF
 * @mutant i < 256u => i < 252u
 * @mutant - 2u => - 1u
 * @mutant 0x62u => 0x64u
 */
#include "sor3_b015.h"
#include "sor3_spec.h"

SOR3_SPEC(02C148) {
    sor3_shadow_start_2c148(in->a[0], in->a[2]);
    return (uint16_t)ref->end.d[1] == 0xFFFFu;
}
