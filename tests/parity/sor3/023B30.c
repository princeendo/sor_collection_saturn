/*
 * @try A0+58.b=0..FF/33
 * @mutant & 0x4Fu => & 0x5Fu
 * @mutant object, 2u => object, 4u
 */
#include "sor3_b014.h"
#include "sor3_spec.h"

SOR3_SPEC(023B30) {
    sor3_foe_restart(in->a[0]);
    return true;
}
