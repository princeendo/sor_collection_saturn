/*
 * @try FFF710.w=100 A0+40.w=F7..F9 A0+D8.l=FFFFE000 FFE044.w=C1..C3 FFE040.w=19F..1A1
 * @try FFF710.w=100 A0+40.w=237..239 A0+D8.l=FFFFE000 FFE044.w=C2 FFE040.w=1A0 A0+F6.b=81 A0+F7.b=81
 * @try FFF710.w=0 A0+40.w=FFF7..FFF9 A0+D8.l=FFFFE000 FFE044.w=8000 FFE040.w=8000
 * @try FFF710.w=7FF0 A0+40.w=0 A0+D8.l=FFFFE000
 * @mutant (int16_t)(view - 8u) <= x => (int16_t)(view - 8u) < x
 * @mutant (int16_t)(view + 0x138u) >= x => (int16_t)(view + 0x138u) > x
 * @mutant <= 0xC2u => < 0xC2u
 * @mutant 0xA0u) < sor3_r16 => 0xA0u) <= sor3_r16
 */
#include "sor3_b013.h"
#include "sor3_spec.h"

SOR3_SPEC(021F4C) {
    sor3_boss_come_back_21f4c(in->a[0]);
    return true;
}
