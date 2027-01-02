/*
 * @returns D0.b
 * @try from 00E080 FFFB0E.w=? x4
 * @try from 00E080 FFFB0E.w=FFFF
 * @mutant 5u * => 4u *
 * @mutant 14097u => 14098u
 */
#include "sor3_b005.h"
#include "sor3_spec.h"

SOR3_SPEC(JP008268) {
    (void)in;
    return sor3_jp_random() == (uint8_t)ref->end.d[0];
}
