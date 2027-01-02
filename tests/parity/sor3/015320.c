/*
 * @try A0+D0.w=0..2 A0+48.l=12345678 A0+4C.l=? A0+C8.l=?
 * @try A0+D0.w=8000..8001 A0+48.l=? A0+C8.l=?
 * @mutant & 0x8000u) == 0u => & 0x8000u) != 0u
 * @mutant 0x94u, speed => 0x94u, left
 */
#include "sor3_b009.h"
#include "sor3_spec.h"

SOR3_SPEC(015320) {
    sor3_foe_swing_15320(in->a[0]);
    return true;
}
