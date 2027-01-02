/*
 * @try A0+CD.b=0..2 A0+E.w=FFFE..FFFF A0+DE.b=FE
 * @mutant 2u * sor3_r8 => 1u * sor3_r8
 * @mutant | 1u => | 2u
 */
#include "sor3_b009.h"
#include "sor3_spec.h"

SOR3_SPEC(01623C) {
    sor3_foe_next_1623c(in->a[0]);
    return true;
}
