/*
 * @try FF8804.b=0 FF8805.b=0..3
 * @try FF8804.b=6..8
 * @mutant COUNT_A, 8u => COUNT_A, 7u
 * @mutant 62u => 63u
 */
#include "sor3_b020.h"
#include "sor3_spec.h"

SOR3_SPEC(03FFFC) {
    (void)in, (void)ref;
    sor3_stage_colour_03FFFC();
    return true;
}
