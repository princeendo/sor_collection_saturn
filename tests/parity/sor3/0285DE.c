/*
 * @try A0+E.w=0..1 A0+1A.w=2..A/8
 * @try A0+1A.w=0..1
 * @mutant - 2u) & 0xFFFFu) => - 2u))
 * @mutant sor3_r16(object + 0x3Cu) - 0x18u => 0u - 0x18u
 * @mutant right == 0u => right != 0u
 * @mutant - 0x18u => - 0x10u
 */
#include "sor3_b014.h"
#include "sor3_spec.h"

SOR3_SPEC(0285DE) {
    sor3_part_throw(in->a[0]);
    return true;
}
