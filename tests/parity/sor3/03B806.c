/*
 * @try FF8804.b=0 FF8805.b=0..3
 * @try FF8804.b=1..3
 * @mutant COUNT_A, 2u => COUNT_A, 3u
 * @mutant 36u => 37u
 * @mutant set + 4 => set + 2
 */
#include "sor3_b019.h"
#include "sor3_spec.h"

SOR3_SPEC(03B806) {
    (void)in, (void)ref;
    sor3_stage_colour_03B806();
    return true;
}
