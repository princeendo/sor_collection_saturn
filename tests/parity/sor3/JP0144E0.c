/*
 * With no line ($FFF529 = 0; the game never has it) the C stops. No @faults: the loop that
 * overwrites work RAM is no place where the code ends, and the original never comes back from it.
 * @returns C
 * @try FFF50C.b=0..4 FFF50B.b=0..1
 * @try FFF50C.b=0 FFF50B.b=7F..81 D0.b=5
 * @try FFF50C.b=FF FFF50B.b=0 D0.l=12345687
 * @try FFF50C.b=0 FFF50B.b=0 FFF529.b=1..3 A2+0.w=? A2+2.w=? A2+1E.w=FFFF x4
 * @try FFF50C.b=0 FFF50B.b=0 FFF529.b=1 A2+0.w=567 A2+2.w=675 A2+4.w=756 A2+6.w=F0F
 * @mutant part_of - 6u => part_of - 5u
 * @mutant == 3u => == 2u
 * @mutant part_of > 6u => part_of > 7u
 */
#include "sor3_b008.h"
#include "sor3_spec.h"

SOR3_SPEC(JP0144E0) {
    return sor3_jp_darker_144e0(in->a[2], (uint8_t)in->d[0]) == sor3_flag(ref, 'C');
}
