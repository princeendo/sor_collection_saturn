/*
 * With no line ($FFF529 = 0; the game never has it) the C stops. No @faults: the loop that
 * overwrites work RAM is no place where the code ends, and the original even comes back from it.
 * @returns C
 * @try FFF50C.b=0..5 FFF50B.b=0..1
 * @try FFF50C.b=0 FFF50B.b=7F..81 D0.b=5
 * @try FFF50C.b=0..4 FFF50B.b=0 FFF529.b=1..2 A3+0.w=? A3+2.w=? A3+4.w=? A3+1E.w=?
 * @try FFF50C.b=0..3 FFF50B.b=0 A3+0.w=FFFF A3+2.w=0 A3+4.w=F0F A3+6.w=F0
 * @try FFF50C.b=7F..81 FFF50B.b=0 D0.l=12345687 A3+0.w=0 A3+2.w=FFF
 * @mutant == 4u => == 3u
 * @mutant goal, colours, from => goal, from, from
 * @mutant colours_less_one(0x0145B8u) => 15u
 */
#include "sor3_b008.h"
#include "sor3_spec.h"

SOR3_SPEC(JP014542) {
    return sor3_jp_fade_14542(in->a[1], in->a[2], in->a[3], (uint8_t)in->d[0]) == sor3_flag(ref, 'C');
}
