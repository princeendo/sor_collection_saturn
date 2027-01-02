/*
 * @try A0+3C.l=? A0+E.w=35..36 A0+58.b=0..80/80
 * @mutant 2u, 0u => 2u, 2u
 * @mutant 0x80u => 0x40u
 */
#include "sor3_b011.h"
#include "sor3_spec.h"

SOR3_SPEC(01B398) {
    (void)ref;
    sor3_foe_1b398(in->a[0]);
    return true;
}
