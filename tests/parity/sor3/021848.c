/*
 * @try A0+68.w=0..1 A0+1E.b=0..3 A0+18.w=4..5
 * @try A0+68.w=8000..8001 A0+1E.b=EE A0+18.w=FFFF
 * @try A0+68.w=0 A0+1E.b=EE A0+18.w=0
 * @mutant < 5u => < 6u
 * @mutant flags & 0xFDu => flags & 0xFFu
 * @mutant 0xFFFDE000u => 0xFFFEE000u
 * @mutant } else if (sor3_r16(object + 0x18u) < 5u) { => } if (sor3_r16(object + 0x18u) < 5u) {
 */
#include "sor3_b029.h"
#include "sor3_spec.h"

SOR3_SPEC(021848) {
    sor3_gone_up_21848(in->a[0]);
    return true;
}
