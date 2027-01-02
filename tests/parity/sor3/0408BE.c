/*
 * @try A0+1E.b=0..FF/FF A0+5B.b=0..FF/FF
 * @mutant 0x1Eu, 0x10u => 0x1Eu, 2u
 * @mutant 0x30u, 8u => 0x30u, 9u
 * @mutant 0x5Bu, 0x10u => 0x5Bu, 0x20u
 */
#include "sor3_b020.h"
#include "sor3_spec.h"

SOR3_SPEC(0408BE) {
    (void)ref;
    sor3_scenery_0408BE(in->a[0]);
    return true;
}
