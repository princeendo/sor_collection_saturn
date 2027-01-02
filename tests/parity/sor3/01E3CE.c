/*
 * @try A0+DF.b=0..B
 * @try A0+DF.b=FF
 * @mutant 9u => 8u
 * @mutant 9u => 10u
 */
#include "sor3_b011.h"
#include "sor3_spec.h"

SOR3_SPEC(01E3CE) {
    (void)ref;
    sor3_foe_1e3ce(in->a[0]);
    return true;
}
