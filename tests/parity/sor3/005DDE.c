/*
 * Callers read: $005D92 goes on at $001C44, and the five object loops ($0115F6, $021FEE, $02204E,
 * $022084, $02210C). The row changes only flags, and nobody reads them.
 * @try from 00E080 A0+1E.b=0..1 A0+0.w=1234 A0+C.w=5678 A0+58.b=FF FFF508.b=FF FFF528.b=FF
 * @try from 00E080 A0+1E.b=FE..FF
 * @mutant if (!frames_done(object)) return; =>
 * @mutant 0xFFF508, 0u => 0xFFF508, 1u
 * @mutant leave(object); =>
 */
#include "sor3_b005.h"
#include "sor3_spec.h"

SOR3_SPEC(005DDE) {
    (void)ref;
    sor3_battle_5dde(in->a[0]);
    return true;
}
