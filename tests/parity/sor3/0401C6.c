/*
 * @try FF8804.b=0 FF8805.b=0..A
 * @try FF8804.b=6..8
 * @mutant COUNT_A, 8u => COUNT_A, 7u
 * @mutant STEP_A, 10u => STEP_A, 9u
 * @mutant at + 40 => at + 38
 */
#include "sor3_b020.h"
#include "sor3_spec.h"

SOR3_SPEC(0401C6) {
    (void)in, (void)ref;
    sor3_stage_colour_0401C6();
    return true;
}
