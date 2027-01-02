/*
 * Callers read: $018DD2. The row changes no register and no flag.
 * @try from 018E9A A0+CE.w=0
 * @mutant (void)object; => sor3_w16(object, 1u);
 */
#include "sor3_b010.h"
#include "sor3_spec.h"

SOR3_SPEC(019C54) {
    (void)ref;
    sor3_foe_19c54(in->a[0]);
    return true;
}
