/*
 * @try FF8806.b=0 FF8807.b=0..B
 * @try FF8806.b=E..10
 * @mutant 0x10u => 0x0Fu
 * @mutant STEP_B, 10u => STEP_B, 9u
 * @mutant 62u => 61u
 */
#include "sor3_b019.h"
#include "sor3_spec.h"

SOR3_SPEC(03DBA8) {
    (void)in, (void)ref;
    sor3_stage_colour_03DBA8();
    return true;
}
