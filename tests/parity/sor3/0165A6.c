/*
 * @returns C
 * @try A0+4C.l=10000 A0+3C.l=FFFEFFFF..FFFF0001 A0+48.l=? A0+BC.l=?
 * @try A0+4C.l=FFFFC000 A0+3C.l=10000..14000/4000
 * @try A0+4C.l=7FFFFFFF A0+3C.l=0..1
 * @mutant return true; => return false;
 * @mutant 0xAEu, aside => 0xAEu, 0u
 */
#include "sor3_b009.h"
#include "sor3_spec.h"

SOR3_SPEC(0165A6) {
    return sor3_foe_fall_165a6(in->a[0]) == sor3_flag(ref, 'C');
}
