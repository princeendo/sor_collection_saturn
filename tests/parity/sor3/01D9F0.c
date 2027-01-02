/*
 * @try from 01D558 A0+0.w=2
 * @mutant (void)object; => sor3_w16(object, 1u);
 */
#include "sor3_b011.h"
#include "sor3_spec.h"

SOR3_SPEC(01D9F0) {
    (void)ref;
    sor3_foe_1d9f0(in->a[0]);
    return true;
}
