/*
 * Callers read: $013F86, the boss's handler, nothing.
 * @try A0+D0.w=0..1 A0+30.w=9
 * @try A0+D0.w=8000..8001
 * @mutant 0x30u, 4u => 0x30u, 2u
 */
#include "sor3_b026.h"
#include "sor3_spec.h"

SOR3_SPEC(015536) {
    sor3_foe_15536(in->a[0]);
    return true;
}
