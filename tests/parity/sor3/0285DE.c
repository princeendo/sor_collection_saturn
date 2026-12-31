/*
 * @try A0+E.w=0..1 A0+1A.w=2..A/8
 * @mutant right == 0u => right != 0u
 * @mutant - 0x18u => - 0x10u
 */
#include "sor3_b014.h"
#include "sor3_spec.h"

SOR3_SPEC(0285DE) {
    sor3_part_throw(in->a[0]);
    return true;
}
