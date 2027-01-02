/*
 * @try A0+68.w=0..2 FFFB04.w=4..6 FFFB02.w=0..1
 * @try A0+68.w=1 FFFB04.w=5 FFFB02.w=0 A0+7E.w=0..3
 * @try A0+68.w=1 FFFB04.w=5 FFFB02.w=0 A0+7E.w=FFF0
 * @try A0+68.w=8001 A0+1E.b=0..FF/FF
 * @try A0+68.w=9 A0+4C.l=FFFF1800 A0+3C.l=FFFF0000
 * @try A0+68.w=9 A0+4C.l=0 A0+3C.l=FFFE7FFF..FFFE8001
 * @try A0+68.w=9 A0+4C.l=FFFFFFFF A0+3C.l=FFFFFFFF
 * @try A0+68.w=9 A0+4C.l=80000000..80000001 A0+3C.l=? A0+48.l=?
 * @mutant GAIN_UP : => (GAIN_UP + 1) :
 * @mutant != 5u || => != 5u &&
 * @mutant 0xFFFC0000u => 0xFFFD0000u
 * @mutant (int32_t)(int16_t) => 
 */
#include "sor3_b008.h"
#include "sor3_spec.h"

SOR3_SPEC(0120E4) {
    return sor3_thing_fall_120e4(in->a[0]) == sor3_spec_dropped();
}
