/*
 * @try A0+E.w=FFFE..FFFF
 * @mutant sor3_w16(object, 2u) => sor3_w16(object, 0u)
 */
#include "sor3_b012.h"
#include "sor3_spec.h"

SOR3_SPEC(02045E) {
    sor3_foe_again_2045e(in->a[0]);
    return true;
}
