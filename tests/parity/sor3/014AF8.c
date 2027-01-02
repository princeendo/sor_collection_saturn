/*
 * @try A0+E.w=FFFE..FFFF A0+1E.b=0 A0+58.b=0 A0+C6.b=FF A0+3C.l=12345678
 * @mutant 0xD0u => 0xD2u
 */
#include "sor3_b008.h"
#include "sor3_spec.h"

SOR3_SPEC(014AF8) {
    sor3_foe_walk_14af8(in->a[0]);
    return true;
}
