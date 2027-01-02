/*
 * @try A0+1E.b=10 A0+0.w=0..3
 * @try A0+1E.b=10..12/2 A0+16.w=0..2
 * @try A0+1E.b=10 A0+16.w=1 A0+18.w=0..3
 * @try A0+1E.b=90 A0+16.w=1 A0+18.w=2..3
 * @try A0+1E.b=90 A0+10.w=FFFF
 * @try A0+1E.b=10 A0+10.w=FFFF A0+58.b=FF
 * @try A0+E.w+=1
 * @try A0+C.w+=1 A0+10.w=FFFF
 * @try FFF624.w=8000
 * @try A0.l=FFFFE900..FFFFEA00/100 A0+0.w=2 A0+1E.b=10 A0+10.w=FFFF A0+58.b=FF A0+C.w=0 A0+E.w=0
 * @mutant 0x10u) == 0u || => 0x10u) == 0u &&
 * @mutant + 6u)); => + 8u));
 * @mutant == 1u && => == 1u ||
 * @mutant < 0xEA00u => < 0xE900u
 * @mutant 0xFFu) << 4 => 0x1FFu) << 4
 * @mutant + 8u)); => + 6u));
 */
#include "sor3_b003.h"
#include "sor3_spec.h"

SOR3_SPEC(001C44) {
    sor3_animate(in->a[0]);
    return true;
}
