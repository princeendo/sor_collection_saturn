/*
 * @try FF8806.b=0 FF8807.b=0..D
 * @try FF8806.b=2..4
 * @mutant COUNT_B, 4u => COUNT_B, 5u
 * @mutant STEP_B, 12u => STEP_B, 11u
 */
#include "sor3_b020.h"
#include "sor3_spec.h"

SOR3_SPEC(04015E) {
    (void)in, (void)ref;
    sor3_stage_colour_04015E();
    return true;
}
