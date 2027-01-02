/*
 * @try A0+E.w=FFFE..FFFF A0+1E.b=0..FF/FF
 * @mutant 0x0Au => 0x0Cu
 */
#include "sor3_b015.h"
#include "sor3_spec.h"

SOR3_SPEC(029A42) {
    sor3_part_29a42(in->a[0]);
    return true;
}
