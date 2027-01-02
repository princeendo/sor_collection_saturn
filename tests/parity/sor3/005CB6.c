/*
 * @try from 00E080 A0+1E.b=0..3 A0+E.w=35..36
 * @try from 00E080 A0+1E.b=FE..FF A0+E.w=FFFF
 * @mutant if (!frames_done(object)) return; =>
 * @mutant 2u); => 3u);
 * @mutant & 1u); => & 3u);
 */
#include "sor3_b005.h"
#include "sor3_spec.h"

SOR3_SPEC(005CB6) {
    (void)ref;
    sor3_battle_5cb6(in->a[0]);
    return true;
}
