/*
 * @try A0+1E.b=0..1 A0+E.w=FFFE..FFFF A0+95.b=5 A0+99.b=5
 * @try A0+1E.b=FE..FF
 * @mutant 0x4Cu => 0x4Eu
 * @mutant & 1u) == 0u => & 3u) == 0u
 */
#include "sor3_b012.h"
#include "sor3_spec.h"

SOR3_SPEC(020EDE) {
    sor3_foe_leap_20ede(in->a[0]);
    return true;
}
