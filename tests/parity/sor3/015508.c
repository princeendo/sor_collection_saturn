/*
 * @try A0+BB.b=2..4
 * @try A0+BB.b=83
 * @mutant != 3u => == 2u
 * @mutant 0x10u => 0x11u
 */
#include "sor3_b009.h"
#include "sor3_spec.h"

SOR3_SPEC(015508) {
    sor3_foe_15508(in->a[0]);
    return true;
}
