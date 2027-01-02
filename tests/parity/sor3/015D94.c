/*
 * @try A0+D0.w=0..2 A0+48.l=?
 * @try A0+D0.w=8000..8001
 * @mutant 0x58u => 0x59u
 */
#include "sor3_b009.h"
#include "sor3_spec.h"

SOR3_SPEC(015D94) {
    sor3_foe_15d94(in->a[0]);
    return true;
}
