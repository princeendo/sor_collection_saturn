/*
 * No capture; the only caller ($0442C6) reads no register after it.
 *
 * @try from 048442 FF8804.b=0 FF8805.b=0..F
 * @try from 048442 FF8804.b=1..3
 * @mutant COUNT_A, 2u => COUNT_A, 3u
 * @mutant STEP_A, 14u => STEP_A, 13u
 * @mutant 33u => 32u
 */
#include "sor3_b021.h"
#include "sor3_spec.h"

SOR3_SPEC(0444AE) {
    (void)in, (void)ref;
    sor3_screen_colour_0444AE();
    return true;
}
