/*
 * @try A0+0.w=0..E
 * @mutant if (!follows(object)) return; => 
 * @mutant sor3_r16(part + 2u) + 8u => sor3_r16(part + 2u)
 */
#include "sor3_b014.h"
#include "sor3_spec.h"

SOR3_SPEC(0268FA) {
    sor3_part_follow(in->a[0]);
    return true;
}
