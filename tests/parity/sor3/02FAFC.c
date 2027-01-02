/*
 * @try A0+D2.w=0..7 A0+D6.w=35 A0+E.w=FFFE..FFFF
 * @try A0+D2.w=FFF8..FFFF A0+D6.w=8001
 * @mutant & 7u => & 15u
 * @mutant to > 0 ? speed : 0u - speed => to > 0 ? 0u - speed : speed
 */
#include "sor3_b015.h"
#include "sor3_spec.h"

SOR3_SPEC(02FAFC) {
    sor3_foe_hover_2fafc(in->a[0]);
    return true;
}
