/*
 * @try FFF800.w=0..2 FFF802.w=0..8 D0.w=10..11
 * @try FFF800.w=8000..8001 D0.w=1234
 * @try FFF800.w=FFFF FFF802.w=FFFE..FFFF
 * @try FFF800.w=0 FFF802.w=0..7 FFFAA0.l=? FFFAA4.l=? FFFAA8.l=? FFFAAC.l=? FFFAB0.l=? FFFAB4.l=? FFFAB8.l=? FFFABC.l=?
 * @try FFF800.w=0 FFF802.w=0..F FFFAA0.l=FFFFFFFF FFFABC.l=FEDC789A FFFA20.l=? FFFA3C.l=?
 * @mutant >> 3 & 0xFFFEu => >> 3 & 0xFFFFu
 * @mutant shift < 12u => shift < 8u
 * @mutant FADE_LEFT, wait => FADE_LEFT, 0x10u
 * @mutant >> 3 => >> 2
 */
#include "sor3_b011.h"
#include "sor3_spec.h"

SOR3_SPEC(01AA0C) {
    (void)ref;
    sor3_fade_step(in->a[2], in->a[1], (uint16_t)in->d[0]);
    return true;
}
