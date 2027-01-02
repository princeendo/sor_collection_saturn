/*
 * @try A0+1E.b=0..1 A0+58.b=0..80/80 A0+E.w=0..1
 * @try A0+1E.b=FF A0+5E.w=E200 A0+48.l=12345678
 * @try A0+1E.b=FE A0+5E.w=E200
 * @mutant ^ 1u => ^ 0u
 * @mutant 0x1Eu) & 1u => 0x1Eu) & 2u
 */
#include "sor3_b010.h"
#include "sor3_spec.h"

SOR3_SPEC(019E7A) {
    (void)ref;
    sor3_foe_19e7a(in->a[0]);
    return true;
}
