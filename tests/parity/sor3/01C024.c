/*
 * @returns N
 * @try A0+CC.w=E300 A0+D8.l=FFDF00 A0+40.w=100 FFE340.w=120 FFDF40.w=FF..121/11
 * @try A0+CC.w=E300 A0+D8.l=FFDF00 A0+40.w=100 FFE340.w=120 FFDF40.w=FF..101
 * @try A0+CC.w=E300 A0+D8.l=FFDF00 A0+40.w=120 FFE340.w=100 FFDF40.w=FF..101
 * @try A0+CC.w=E300 A0+D8.l=FFDF00 A0+40.w=100 FFE340.w=120 FFDF40.w=11F..121
 * @try A0+CC.w=E300 A0+D8.l=FFDF00 A0+40.w=? FFE340.w=? FFDF40.w=? x16
 * @mutant & 0x8000u) != 0u => & 0x8000u) == 0u
 * @mutant (here ^ there) => (here | there)
 */
#include "sor3_b011.h"
#include "sor3_spec.h"

SOR3_SPEC(01C024) {
    return sor3_pair_around(in->a[0]) == sor3_flag(ref, 'N');
}
