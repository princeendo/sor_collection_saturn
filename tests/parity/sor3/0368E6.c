/*
 * @try FF8804.b=0..3 FF8805.b=0..2
 * @mutant 3u)) return => 2u)) return
 * @mutant from + 4 => from + 2
 */
#include "sor3_b018.h"
#include "sor3_spec.h"

SOR3_SPEC(0368E6) {
    sor3_colours_368e6();
    return true;
}
