/*
 * @mutant 0x54u => 0x55u
 */
#include "sor3_b011.h"
#include "sor3_spec.h"

SOR3_SPEC(01BCD2) {
    sor3_foe_rise(in->a[0]);
    return true;
}
