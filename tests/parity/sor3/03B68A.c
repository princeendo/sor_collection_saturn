/*
 * @try FF8806.b=0 FF8807.b=0..3
 * @try FF8806.b=1E..20
 * @try FF8806.b=FF
 * @mutant 0x20u => 0x1Fu
 * @mutant 47u => 46u
 */
#include "sor3_b019.h"
#include "sor3_spec.h"

SOR3_SPEC(03B68A) {
    (void)in, (void)ref;
    sor3_stage_colour_03B68A();
    return true;
}
