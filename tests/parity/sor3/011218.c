/*
 * @try FFFB04.w=0..3 FFFB02.w=0..2 A0+5A.b=8
 * @try FFFB04.w=4..5 FFFB02.w=0..7 A0+5A.b=8
 * @try FFFB04.w=6 FFFB02.w=0..4 A0+5A.b=8
 * @try FFFB04.w=7 FFFB02.w=0..3 A0+5A.b=8
 * @try FFFB04.w=0..1 FFFB02.w=2 A0+5A.b=F7..F8 A0+A.b=?
 * @try FFFB04.w=5 FFFB02.w=4 A0+5A.b=8 A0+3C.w=0..1 A0+A.b=7F..80
 * @try FFFB04.w=5 FFFB02.w=4 A0+5A.b=8 A0+3C.w=100..8000/7F00
 * @try FFFB04.w=2 FFFB02.w=1 A0+5A.b=8 A0+44.w=A7..A9
 * @try FFFB04.w=2 FFFB02.w=1 A0+5A.b=8 A0+44.w=8000
 * @try FFFB04.w=3 FFFB02.w=0 A0+5A.b=8 FF8850.w=F..11 A0+44.w=D0..D2
 * @try FFFB04.w=3 FFFB02.w=0 A0+5A.b=8 FF8850.w=2B..2D A0+44.w=B0..B2
 * @try FFFB04.w=3 FFFB02.w=0 A0+5A.b=8 FF8850.w=10..2C/1C A0+44.w=8000
 * @try FFFB04.w=3 FFFB02.w=1 A0+5A.b=8 A0+44.w=CF..D1
 * @try FFFB04.w=3 FFFB02.w=1 A0+5A.b=8 A0+44.w=8000
 * @try FFFB04.w=0 FFFB02.w=1 A0+5A.b=8 A0+40.w=3AF..3B1
 * @try FFFB04.w=0 FFFB02.w=1 A0+5A.b=8 A0+40.w=8000
 * @mutant y >= 0xA8u => y > 0xA8u
 * @mutant y > 0xD1u => y >= 0xD1u
 * @mutant y > 0xB1u => y >= 0xB1u
 * @mutant y >= 0xD0u => y > 0xD0u
 * @mutant >= 0x3B0u => > 0x3B0u
 * @mutant {BY_PICTURE, FROM_D0, => {BY_PICTURE, FROM_A8,
 * @mutant & 8u) == 0u => & 8u) != 0u
 */
#include "sor3_b007.h"
#include "sor3_spec.h"

SOR3_SPEC(011218) {
    sor3_behind_11218(in->a[0]);
    return true;
}
