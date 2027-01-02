/*
 * @try FF88E3.b=0..9
 * @mutant 4u * => 2u *
 */
#include "sor3_b019.h"
#include "sor3_spec.h"

SOR3_SPEC(03DC8E) {
    (void)in, (void)ref;
    sor3_stage_bounds_03DC8E();
    return true;
}
