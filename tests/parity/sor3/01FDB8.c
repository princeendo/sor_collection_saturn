/*
 * @try D0.l=? A0+3C.l=? A2+3C.l=? A2+44.l=? x4
 * @try D0.l=FFFFFFFF A2+3C.l=0
 * @mutant 0x44u) + height => 0x44u) - height
 * @mutant other + 6u => other + 2u
 */
#include "sor3_b011.h"
#include "sor3_spec.h"

SOR3_SPEC(01FDB8) {
    (void)ref;
    sor3_foe_lift(in->a[0], in->a[2], in->d[0]);
    return true;
}
