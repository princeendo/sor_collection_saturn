/*
 * Callers read: $013F86, the boss's handler, nothing.
 * @try A0+BB.b=1..3
 * @try A0+BB.b=2 A0+B2.w=E100 FFE1BB.b=FF
 * @mutant != 2u => != 1u
 */
#include "sor3_b026.h"
#include "sor3_spec.h"

SOR3_SPEC(01551E) {
    sor3_foe_1551e(in->a[0]);
    return true;
}
