/*
 * @try A0+1E.b=0..1 A0+59.b=FF A0+58.b=FF
 * @try A0+1E.b=FE..FF
 * @mutant & 1u) == 0u => & 3u) == 0u
 */
#include "sor3_b012.h"
#include "sor3_spec.h"

SOR3_SPEC(020C1C) {
    sor3_foe_gone_20c1c(in->a[0]);
    return true;
}
