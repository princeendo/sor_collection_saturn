/*
 * @try FF8804.b=0..8 FF8805.b=0..2
 * @try FF8804.b=0 FF8805.b=3..C
 * @mutant 8u)) return => 7u)) return
 * @mutant 12u), 2u => 11u), 2u
 */
#include "sor3_b018.h"
#include "sor3_spec.h"

SOR3_SPEC(0381A2) {
    sor3_colours_381a2();
    return true;
}
