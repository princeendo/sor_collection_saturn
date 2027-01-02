/*
 * @try A0+E.w=FFFE..FFFF A0+1E.b=0..FF/FF
 * @mutant 0x0Cu => 0x0Au
 */
#include "sor3_b015.h"
#include "sor3_spec.h"

SOR3_SPEC(029A6C) {
    sor3_part_29a6c(in->a[0]);
    return true;
}
