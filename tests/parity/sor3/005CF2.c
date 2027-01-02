/*
 * Callers read: $005C90 goes on at $001C44, and the five object loops ($0115F6, $021FEE, $02204E,
 * $022084, $02210C). The row changes only flags, and nobody reads them.
 * @try from 00E080 A0+1E.b=0..3 A0+E.w=35..36
 * @try from 00E080 A0+1E.b=FE..FF A0+E.w=FFFF
 * @mutant if (!frames_done(object)) return; =>
 * @mutant 0x0Au); => 2u);
 * @mutant & 1u); => & 3u);
 */
#include "sor3_b005.h"
#include "sor3_spec.h"

SOR3_SPEC(005CF2) {
    (void)ref;
    sor3_battle_5cf2(in->a[0]);
    return true;
}
