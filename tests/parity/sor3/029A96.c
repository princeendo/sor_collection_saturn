/*
 * @try A0+E.w=FFFE..FFFF A0+1E.b=0..FF/FF
 * @mutant 0x0Eu => 0x0Au
 */
#include "sor3_b015.h"
#include "sor3_spec.h"

SOR3_SPEC(029A96) {
    sor3_part_29a96(in->a[0]);
    return true;
}
