/*
 * @try FF886C.w=0..1 A0+1E.b=0..2/2
 * @try FF886C.w=8000
 * @mutant != 0u => == 1u
 * @mutant set_bits(object + 0x1Eu, 2u); =>
 */
#include "sor3_b010.h"
#include "sor3_spec.h"

SOR3_SPEC(0194B4) {
    (void)ref;
    sor3_foe_194b4(in->a[0]);
    return true;
}
