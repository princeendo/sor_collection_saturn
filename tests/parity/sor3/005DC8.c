/*
 * @try from 00E080 A0+0.w=1234 A0+C.w=5678 A0+58.b=FF A0+1E.b=FF FFF517.b=0
 * @mutant 0xFFu => 1u
 * @mutant leave(object); =>
 */
#include "sor3_b005.h"
#include "sor3_spec.h"

SOR3_SPEC(005DC8) {
    (void)ref;
    sor3_battle_5dc8(in->a[0]);
    return true;
}
