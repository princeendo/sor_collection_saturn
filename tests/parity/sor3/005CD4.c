/*
 * @try from 00E080 A0+1E.b=0..1 A0+6C.l=FFE000 FFE018.w=0..2
 * @try from 00E080 A0+1E.b=1 A0+6C.l=FFE000 FFE018.w=101
 * @mutant if (!frames_done(object)) return; =>
 * @mutant == 1u => != 0u
 * @mutant 0x18u => 0x16u
 */
#include "sor3_b005.h"
#include "sor3_spec.h"

SOR3_SPEC(005CD4) {
    (void)ref;
    sor3_battle_5cd4(in->a[0]);
    return true;
}
