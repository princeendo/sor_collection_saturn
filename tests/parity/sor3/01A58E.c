/*
 * @try A0+BF.b=0..1 A0+CE.w=0..1
 * @try A0+BF.b=FF A0+CE.w=8000
 * @try A0+BF.b=FE A0+DE.b=0
 * @try A0+BF.b=1 A0+CE.w=8001
 * @mutant (int16_t)left < 0 => left == 0xFFFFu
 * @mutant 0xBFu) & 1u => 0xBFu) & 3u
 */
#include "sor3_b010.h"
#include "sor3_spec.h"

SOR3_SPEC(01A58E) {
    (void)ref;
    sor3_foe_1a58e(in->a[0]);
    return true;
}
