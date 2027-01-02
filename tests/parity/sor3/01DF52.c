/*
 * @try A0+70.w=0..7 A0+72.w=0..1
 * @try A0+70.w=0..7 A0+72.w=7FFF..8000 A0+50.l=? A0+54.l=?
 * @try A0+70.w=8..F A0+72.w=? A0+50.l=? A0+54.l=?
 * @mutant signs[0], step) >> 1 => signs[0], step)
 * @mutant signs[1], step) => signs[0], step)
 * @mutant & 7u => & 3u
 */
#include "sor3_b011.h"
#include "sor3_spec.h"

SOR3_SPEC(01DF52) {
    (void)ref;
    sor3_fly_speed(in->a[0]);
    return true;
}
