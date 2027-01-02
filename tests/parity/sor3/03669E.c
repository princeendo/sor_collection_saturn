/*
 * @try FF8806.b=0..6 FF8807.b=0..2
 * @mutant 6u)) return => 5u)) return
 * @mutant 0xFFFA4E => 0xFFFA4C
 */
#include "sor3_b018.h"
#include "sor3_spec.h"

SOR3_SPEC(03669E) {
    sor3_colours_3669e();
    return true;
}
