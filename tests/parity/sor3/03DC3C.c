/*
 * @try FF8880.w=0..1 D0.w=0..6/2
 * @try FF8880.w=6BF..6C1 D0.w=0..6/2
 * @mutant place == 0u ? => place != 0u ?
 * @mutant 2u * from => from
 */
#include "sor3_b019.h"
#include "sor3_spec.h"

SOR3_SPEC(03DC3C) {
    (void)ref;
    sor3_stage_bounds_03DC3C((uint16_t)in->d[0]);
    return true;
}
