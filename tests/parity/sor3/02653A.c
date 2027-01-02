/*
 * @try A0+CE.w=0 A0+40.w=100 FFF710.w=70..71
 * @try A0+CE.w=0 A0+40.w=100 FFF710.w=A7..A9 FF8816.b=3 A0+E.w=20..21
 * @try A0+CE.w=0 A0+40.w=100 FFF710.w=0 FFED02.l=1234567 FFED06.l=89ABCD
 * @try A0+CE.w=0 A0+40.w=100 FFF710.w=0 FFED02.l=1230000 FFED06.l=70000
 * @try A0+CE.w=0 A0+40.w=100 FFF710.w=0 FFED02.l=123FFFF FFED06.l=F0001
 * @try A0+CE.w=1 A0+4C.l=FFFFBFFF..FFFFC000 A0+3C.l=0 A0+5A.b=0
 * @try A0+CE.w=1 A0+4C.l=10000 A0+3C.l=FFFEFFFF..FFFF0000 A0+5A.b=80
 * @try A0+CE.w=1 A0+4C.l=10000 A0+3C.l=0 A0+5A.b=FF A0+DE.b=FF A0+6F.b=FF A0+58.b=0 A0+E.w=20..21
 * @try A0+CE.w=8000 A0+4C.l=10000 A0+3C.l=0
 * @mutant x >= 0x90u => x > 0x90u
 * @mutant x < 0x58u => x <= 0x58u
 * @mutant / 16u + 8u => / 16u + 9u
 * @mutant seat << 16 | 0xFFFFu => seat << 16
 * @mutant 40u << 10 => 41u << 10
 * @mutant 0xFBu, 0u => 0xFFu, 0u
 * @mutant object + 0xDEu, 0xFEu => object + 0xDEu, 0xFCu
 * @mutant 0x8200342u => 0x8200343u
 */
#include "sor3_b031.h"
#include "sor3_spec.h"

SOR3_SPEC(02653A) {
    sor3_foe_rides_2653a(in->a[0]);
    return true;
}
