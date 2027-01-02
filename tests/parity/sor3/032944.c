/*
 * @try A0+78.w=10 FFF710.w=10..11 FF8821.b=0..1 A0+7C.w=BE..C0
 * @try A0+78.w=10 FFF710.w=10 A0+7C.w=6..20 FF8822.b=0
 * @try A0+7C.w=10 FF8822.b=0 A0+40.w=10C..110
 * @try A0+7C.w=10 FF8822.b=1 A0+40.w=2F..34
 * @try A0+7C.w=10 FF8822.b=0..1 A0+40.w=7FFD..8003
 * @try A0+7C.w=17..18 FF8822.b=1 A0+1E.b=0..FF/FF
 * @try A0+7C.w=BF FF8821.b=0 FF8822.b=1 A0+1E.b=FF
 * @try A0+78.w=10 FFF710.w=10 FF8821.b=0 A0+7C.w=17F..1BF/40
 * @mutant x < 0x110 => x < 0x10E
 * @mutant x > 0x30 => x > 0x32
 * @mutant time & 0x18u => time & 0x08u
 */
#include "sor3_b017.h"
#include "sor3_spec.h"

SOR3_SPEC(032944) {
    sor3_go_sign(in->a[0]);
    return true;
}
