/*
 * @try FF8804.b=0 FF8805.b=0..F
 * @try FF8804.b=6..8
 * @try FF8804.b=0..FF/FF FF8805.b=FF
 * @mutant COUNT_A, 8u => COUNT_A, 7u
 * @mutant 14u => 13u
 */
#include "sor3_b019.h"
#include "sor3_spec.h"

SOR3_SPEC(03B6D0) {
    (void)in, (void)ref;
    sor3_stage_colour_03B6D0();
    return true;
}
