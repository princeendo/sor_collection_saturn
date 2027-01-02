/*
 * @returns C
 * @try FFF50C.b=0..9 FFF50B.b=0..1
 * @try FFF50C.b=0..7 FFF50B.b=80..81 D0.l=12345683
 * @try FFF50C.b=0..7 FFF50B.b=0 FFF626.w=? FFF628.w=? FFF62A.w=? FFF642.w=?
 * @try FFF50C.b=0..8/8 FFF50B.b=0 A2+0.w=? A2+2.w=? A2+4.w=? A2+1C.w=? A2+1E.w=?
 * @try FFF50C.b=0..7 FFF50B.b=0 A1.l=FFFFFAA0 FFFAA2.w=? FFFAA4.w=? FFFABC.w=? FFFABE.w=?
 * @try FFF50C.b=0..7 FFF50B.b=0 FFF626.w=0 FFF628.w=FFF A1.l=FFFFFAA0 FFFAA2.w=FFF FFFAA4.w=0
 * @try FFF50C.b=FF FFF50B.b=0 FFF626.w=? FFF628.w=?
 * @mutant >> 3 => >> 2
 * @mutant (b < a ? a - way => (b <= a ? a + way
 * @mutant i < 60u => i < 56u
 * @mutant == 8u => == 7u
 */
#include "sor3_b012.h"
#include "sor3_spec.h"

SOR3_SPEC(021330) {
    return sor3_fade_21330(in->a[1], in->a[2], (uint8_t)in->d[0]) == sor3_flag(ref, 'C');
}
