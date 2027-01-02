/*
 * @try from 01A7A0 A0+C5.b=0..20/20 A0+1E.b=0..10/10 A0+58.b=0..80/80 A0+E.w=35..36 A0+DE.b=0
 * @try from 01A7A0 A0+C5.b=DF..E0 A0+1E.b=FF A0+58.b=FF
 * @mutant & 0x20u) != 0u => & 0x20u) == 0u
 * @mutant 9u => 8u
 * @mutant 2u, 0u => 2u, 6u
 */
#include "sor3_b011.h"
#include "sor3_spec.h"

SOR3_SPEC(01B9D8) {
    (void)ref;
    sor3_foe_1b9d8(in->a[0]);
    return true;
}
