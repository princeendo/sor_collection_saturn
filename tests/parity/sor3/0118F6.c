/*
 * @returns C D1.w
 * @try A0+44.w=100 A0+30.w=8 A3+30.w=6 A3+44.w=F1..F3
 * @try A0+44.w=100 A0+30.w=8 A3+30.w=6 A3+44.w=10D..10F
 * @try A0+44.w=0 A0+30.w=3FFF..4001 A3+30.w=0 A3+44.w=0
 * @try A0+44.w=8000 A0+30.w=10 A3+30.w=4010 A3+44.w=0..8000/4000
 * @try A0+44.w=? A0+30.w=? A3+30.w=? A3+44.w=? x8
 * @mutant over < 0 || => over <= 0 ||
 * @mutant over > ( => over >= (
 * @mutant 2u * (mine => 1u * (mine
 */
#include "sor3_b007.h"
#include "sor3_spec.h"

SOR3_SPEC(0118F6) {
    const int32_t over = sor3_near_118f6(in->a[0], in->a[3]);
    if ((over >= 0) != sor3_flag(ref, 'C')) return false;
    return over < 0 || over == (uint16_t)ref->end.d[1];
}
