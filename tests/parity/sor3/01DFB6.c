/*
 * @try A0+70.w=0..7
 * @mutant 2u * sor3 => 1u * sor3
 */
#include "sor3_b011.h"
#include "sor3_spec.h"

SOR3_SPEC(01DFB6) {
    (void)ref;
    sor3_fly_frame(in->a[0]);
    return true;
}
