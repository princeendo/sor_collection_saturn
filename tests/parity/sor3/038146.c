/*
 * @try FF8809.b=0..8 FF880A.b=0..3
 * @try FF8809.b=0 FF880A.b=3..6
 * @mutant 8u)) return => 7u)) return
 * @mutant 6u), 2u => 7u), 2u
 */
#include "sor3_b018.h"
#include "sor3_spec.h"

SOR3_SPEC(038146) {
    sor3_colours_38146();
    return true;
}
