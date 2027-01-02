/*
 * @try FF8804.b=0..5 FF8805.b=0..7
 * @mutant 5u)) return => 4u)) return
 * @mutant 7u), 2u => 6u), 2u
 */
#include "sor3_b018.h"
#include "sor3_spec.h"

SOR3_SPEC(036640) {
    sor3_colours_36640();
    return true;
}
