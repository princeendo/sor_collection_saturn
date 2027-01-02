/*
 * @try A0+D0.w=0..2 A0+E.w=0..1
 * @try A0+D0.w=8000..8001
 * @try A0+D0.w=FFFF A0+1E.b=FF
 * @try A0+44.w=FFF0 A0+D0.w=0
 * @mutant (int16_t)left >= 0 => left != 0xFFFFu
 * @mutant + 0x28u => + 0x27u
 * @mutant leap + 8 => leap + 4
 */
#include "sor3_b010.h"
#include "sor3_spec.h"

SOR3_SPEC(01939C) {
    (void)ref;
    sor3_foe_1939c(in->a[0]);
    return true;
}
