/*
 * @try A0+DF.b=0..7
 * @try A0+DF.b=FF A0+DE.b=FF
 * @try A0+8A.w=0..3 A0+6C.b=0..FF/33
 * @try A0+8A.w=FFFF A0+6C.b=FF
 * @try A0+1E.b=0..80/80 A0+58.b=0..80/80 A0+E.w=0..1
 * @mutant i = 0xACu => i = 0xAEu
 * @mutant & 0xFEu => & 0xFFu
 * @mutant 0xCAu)); => 0xC8u));
 * @mutant life / 6u => life / 5u
 * @mutant 0xB8u => 0xB6u
 */
#include "sor3_b010.h"
#include "sor3_spec.h"

SOR3_SPEC(017F68) {
    (void)ref;
    sor3_foe_17f68(in->a[0]);
    return true;
}
