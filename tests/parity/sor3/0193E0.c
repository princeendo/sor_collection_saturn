/*
 * @try A0+48.l=10000 A0+BA.l=FFFF..10001
 * @try A0+48.l=0..1 A0+BA.l=10000
 * @try A0+48.l=? A0+BA.l=? x4
 * @mutant speed != 0u => (speed >> 16) != 0u
 * @mutant 0x28u => 0x29u
 */
#include "sor3_b010.h"
#include "sor3_spec.h"

SOR3_SPEC(0193E0) {
    (void)ref;
    sor3_foe_193e0(in->a[0]);
    return true;
}
