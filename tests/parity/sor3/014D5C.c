/*
 * @try A0+4C.l=10000 A0+3C.l=FFFEFFFF..FFFF0001 A0+38.l=12345678
 * @try A0+4C.l=FFFFE000 A0+3C.l=0..2000/2000
 * @try A0+4C.l=7FFFFFFF A0+3C.l=0..1
 * @mutant + 0x4000u => + 0x3000u
 * @mutant (height & 0x80000000u) != 0u => (speed & 0x80000000u) != 0u
 */
#include "sor3_b008.h"
#include "sor3_spec.h"

SOR3_SPEC(014D5C) {
    sor3_foe_fly_14d5c(in->a[0]);
    return true;
}
