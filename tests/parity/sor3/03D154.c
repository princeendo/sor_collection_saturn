/*
 * @try FF8804.b=0..3
 * @mutant 8u * => 6u *
 * @mutant 36u => 37u
 */
#include "sor3_b019.h"
#include "sor3_spec.h"

SOR3_SPEC(03D154) {
    (void)in, (void)ref;
    sor3_stage_colour_03D154();
    return true;
}
