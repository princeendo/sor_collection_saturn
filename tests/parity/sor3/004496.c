/*
 * @try A1+F0.b=0 A1+80.l=C34F..C351 A1+8A.w=8..A
 * @try A1+F0.b=9 A1+80.l=F4235..F4240/1
 * @try A1+F0.b=A A1+80.l=FFFFFFFF
 * @try A1+F0.b=1 A1+80.l=80000000 A1+8A.w=FFFF A1+86.b=FE
 * @mutant > MOST) => > MOST + 1)
 * @mutant > sor3_r32(player + 0x80u)) return => >= sor3_r32(player + 0x80u)) return
 * @mutant sor3_edition != SOR3_JP || lives => lives
 * @mutant lives < 9u => lives < 10u
 */
#include "sor3_b004.h"
#include "sor3_spec.h"

SOR3_SPEC(004496) {
    sor3_points_life(in->a[1]);
    return true;
}
