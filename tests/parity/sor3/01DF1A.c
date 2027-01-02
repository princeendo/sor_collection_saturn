/*
 * @returns D0.w
 * @try A0+70.w=0..7 D0.w=0..7
 * @try A0+70.w=8..F D0.w=0..7
 * @try A0+70.w=0..7 D0.w=8..C
 * @try A0+70.w=? D0.w=? x16
 * @try A0+70.w=8000 D0.w=0..7
 * @try A0+70.w=0..7 D0.w=7FFC..8003
 * @try A0+70.w=0..7 D0.w=FFFC..FFFF
 * @mutant behind <= 3u => behind <= 4u
 * @mutant over) < 4u => over) < 3u
 * @mutant now + 4u => now + 3u
 */
#include "sor3_b011.h"
#include "sor3_spec.h"

SOR3_SPEC(01DF1A) {
    return sor3_fly_turn(in->a[0], (uint16_t)in->d[0]) == (uint16_t)ref->end.d[0];
}
