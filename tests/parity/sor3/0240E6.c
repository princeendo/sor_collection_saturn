/*
 * @try A0+3C.w=3F..42 A0+4C.l=0
 * @try A0+3C.w=F000..F001 A0+4C.l=0 A0+6C.b=0
 * @try A0+3C.w=40 A0+3E.w=FFFF A0+4C.l=0..1
 * @try A0+3C.w=FFC0 A0+4C.l=FBFFF..FC001 A0+6C.b=0
 * @try A0+3C.w=FFC0 A0+4C.l=FFFC0000 A0+6C.b=1..2 A0+8A.w=0..2
 * @try A0+3C.w=FFC0 A0+4C.l=10000 A0+6C.b=1 A0+8A.w=8000
 * @try A0+3C.w=FFC0 A0+4C.l=10000 A0+6C.b=81 A0+8A.w=1
 * @try A0+3C.w=50 A0+4C.l=10000 A0+C.w=20..24/2
 * @mutant <= 0xF000u => < 0xF000u
 * @mutant > 0x40u => >= 0x40u
 * @mutant < 0x10u ? => <= 0x10u ?
 * @mutant 16u << 10 => 15u << 10
 * @mutant strength == 0u && lives != 0u => strength == 0u
 * @mutant object + 0x6Du, 0x34u => object + 0x6Du, 0x33u
 * @mutant sor3_hit_voice(object); =>
 */
#include "sor3_b030.h"
#include "sor3_spec.h"

SOR3_SPEC(0240E6) {
    sor3_part_falls_240e6(in->a[0]);
    return true;
}
