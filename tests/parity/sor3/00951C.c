/*
 * @try A0+1E.b=0..1 A0+18.w=0..3 A0+16.w=0..2 A0+68.b=0..1 A0+F.b=0..1
 * @try A0+1E.b=0 A0+18.w=1 A0+68.b=FE..FF
 * @try A0+1E.b=0 A0+18.w=2 A0+16.w=1 A0+50.w=8 A0+F.b=0..1 A0+3C.l=?
 * @try A0+1E.b=FF A0+38.l=? A0+E.w=FFFE..FFFF A0+58.b=0
 * @try A0+1E.b=FE A0+18.w=102 A0+16.w=1
 * @mutant 0x10u : 0xFFF0u => 0xFFF0u : 0x10u
 * @mutant once | 1u => once
 * @mutant 0x16u, 8u => 0x16u, 4u
 * @mutant & 1u) ^ 1u => & 1u)
 */
#include "sor3_b005.h"
#include "sor3_spec.h"

SOR3_SPEC(00951C) {
    (void)ref;
    sor3_player_951c(in->a[0]);
    return true;
}
