/*
 * @returns C
 * @try FFF50C.b=0..5 FFF50B.b=0..1
 * @try FFF50C.b=0 FFF50B.b=7F..81 D0.b=5
 * @try FFF50C.b=0 FFF50B.b=0 A2+2.w=? A2+4.w=? A2+6.w=? A2+1E.w=? A2+3C.w=? x4
 * @try FFF50C.b=1..3 FFF50B.b=0 FFF626.w=? FFF628.w=? FFF642.w=? x2
 * @try FFF50C.b=7F..81 FFF50B.b=0 D0.l=12345687 FFF626.w=0 FFF628.w=FFF
 * @mutant i < 60u => i < 56u
 * @mutant BEFORE, 14u => BEFORE, 15u
 * @mutant (sor3_r8(DONE) == 0u) => (sor3_r8(DONE) == 1u)
 * @mutant goal + 2u => goal
 */
#include "sor3_b008.h"
#include "sor3_spec.h"

SOR3_SPEC(JP0145D6) {
    return sor3_jp_fade_145d6(in->a[1], in->a[2], (uint8_t)in->d[0]) == sor3_flag(ref, 'C');
}
