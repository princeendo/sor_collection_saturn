/*
 * @try FF8806.b=0 FF8807.b=0..5
 * @try FF8806.b=6..8
 * @mutant COUNT_B, 8u => COUNT_B, 7u
 * @mutant STEP_B, 4u => STEP_B, 3u
 */
#include "sor3_b020.h"
#include "sor3_spec.h"

SOR3_SPEC(040046) {
    (void)in, (void)ref;
    sor3_stage_colour_040046();
    return true;
}
