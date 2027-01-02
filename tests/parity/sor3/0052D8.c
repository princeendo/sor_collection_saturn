/*
 * @try A0+6C.b=3..6 FFFB04.w=1..3
 * @try A0+6C.b=FF FFFB04.w=0..8002/8002
 * @mutant health > 4u => health > 5u
 * @mutant > 2u ? => >= 2u ?
 * @mutant 100u * (health => 101u * (health
 */
#include "sor3_b004.h"
#include "sor3_spec.h"

SOR3_SPEC(0052D8) {
    sor3_bonus_health(in->a[0]);
    return true;
}
