/*
 * @try A0+1E.b=0..FF/FF A0+5A.b=0..FF/FF
 * @mutant 0x1Eu, 4u => 0x1Eu, 8u
 * @mutant 0xFF8894 => 0xFF8890
 */
#include "sor3_b019.h"
#include "sor3_spec.h"

SOR3_SPEC(03BDC6) {
    (void)ref;
    sor3_scenery_03BDC6(in->a[0]);
    return true;
}
