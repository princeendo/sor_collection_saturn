/*
 * @try FF8804.b=0 FF8805.b=0..3
 * @try FF8804.b=E..10
 * @mutant 0x10u => 0x0Fu
 * @mutant 60u => 61u
 */
#include "sor3_b019.h"
#include "sor3_spec.h"

SOR3_SPEC(03DA7C) {
    (void)in, (void)ref;
    sor3_stage_colour_03DA7C();
    return true;
}
