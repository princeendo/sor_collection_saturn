/*
 * Callers read: $013F86, the boss's handler, nothing.
 * @try A0+5A.b=FF A0+3C.l=FFFF0000..FFFF0001
 * @try A0+5A.b=FF A0+3C.l=0 A0+4C.l=10000
 * @try A0+5A.b=FF A0+3C.l=0 A0+BC.l=10000
 * @mutant & 0x6Fu => & 0xEFu
 */
#include "sor3_b026.h"
#include "sor3_spec.h"

SOR3_SPEC(01574E) {
    sor3_foe_1574e(in->a[0]);
    return true;
}
