/*
 * @try A0+CE.w=0 FFF514.b=0..3 FFE10E.w=10..11 A0+E.w=20..21 A0+1E.b=1
 * @try A0+CE.w=2 A0+3C.w=FF90 FFE13C.w=FF87..FF88 FFE140.w=100 A0+40.w=F0..100/10
 * @try A0+CE.w=2 A0+3C.w=FF90 FFE13C.w=FF70 FFE140.w=100 A0+40.w=EF..F0
 * @try A0+CE.w=2 A0+3C.w=FF90 FFE13C.w=FF70 FFE140.w=100 A0+40.w=110..111
 * @try A0+CE.w=2 A0+3C.w=FF90 FFE13C.w=FF90..FF91 FFE140.w=100 A0+40.w=100
 * @try A0+CE.w=2 A0+3C.w=8000 FFE13C.w=0 FFE140.w=100 A0+40.w=100 A0+90.l=123456
 * @try A0+CE.w=2 A0+3C.w=FF90 FFE13C.w=FF70 FFE140.w=8000 A0+40.w=0
 * @try A0+CE.w=2 A0+3C.w=FF90 FFE13C.w=FF70 FFE140.w=100 A0+40.w=100 A0+58.b=10 FFE158.b=A0 A0+E.w=6..7
 * @try A0+CE.w=4
 * @try A0+CE.w=6 A0+D4.w=0..1 A0+48.l=FFFA0000 A0+94.b=3
 * @try A0+CE.w=6 A0+D4.w=8 A0+94.b=0..1 A0+5E.w=E100 A0+D0.w=0..1 A0+90.l=FFFFC000
 * @try A0+CE.w=6 A0+D4.w=8 A0+94.b=80..81 A0+5E.w=E100 A0+D0.w=8001 A0+90.l=1C000
 * @try A0+CE.w=8 A0+5E.w=E100 A0+48.l=FFE80000 A0+4C.l=FFF40000
 * @mutant <= 0x10u && => < 0x10u &&
 * @mutant above > 8u => above >= 8u
 * @mutant && above < 0x8000u =>
 * @mutant called & 0xFEu => 0u
 * @mutant 0xFEC00000u : 320u => 320u << 16 : 320u
 * @mutant add32(prey + 0x02u, by); =>
 * @mutant 0u - by => by
 * @mutant 156u => 155u
 */
#include "sor3_b029.h"
#include "sor3_spec.h"

SOR3_SPEC(01FC4C) {
    sor3_foe_carries_off_1fc4c(in->a[0]);
    return true;
}
