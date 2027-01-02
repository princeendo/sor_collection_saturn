/*
 * Callers read: $005C90. The row changes no register and no flag.
 * @try from 00E080 A0+0.w=2
 * @mutant (void)object; => sor3_w16(object, 1u);
 */
#include "sor3_b005.h"
#include "sor3_spec.h"

SOR3_SPEC(005D10) {
    (void)ref;
    sor3_battle_5d10(in->a[0]);
    return true;
}
