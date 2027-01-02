/*
 * @try A0+F.b=0..1 A0+CE.w=1234 A0+3C.l=? A0+48.l=? A0+4C.l=?
 * @try A0+F.b=FE..FF
 * @mutant & 1u) != 0u => & 1u) == 0u
 * @mutant speed + 4 => speed
 */
#include "sor3_b009.h"
#include "sor3_spec.h"

SOR3_SPEC(01665C) {
    sor3_foe_jump_1665c(in->a[0], in->a[1]);
    return true;
}
