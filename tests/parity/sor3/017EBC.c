/*
 * @returns D0.w
 * @try FFE700.w=0 FFE780.w=0 FFE800.w=0 FFE880.w=0 FFE900.w=0..1
 * @try FFE700.w=0 FFE780.w=0 FFE800.w=0 FFE880.w=100
 * @try FFE700.w=0 FFE780.w=0 FFE800.w=8000
 * @try FFE700.w=0 FFE780.w=1
 * @try FFE700.w=1
 * @mutant n < 5u => n < 4u
 */
#include "sor3_b010.h"
#include "sor3_spec.h"

SOR3_SPEC(017EBC) {
    (void)in;
    return sor3_parts_empty() == (uint16_t)ref->end.d[0];
}
