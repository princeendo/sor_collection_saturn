/*
 * @try A0+58.b=DF..E0 A0+9E.w=E000 FFE00C.w=E
 * @try A0+58.b=20 A0+9E.w=E000 FFE00C.w=D..F A0+E.w=0..3 FFE040.w=8000 FFE044.w=FFFF FFE058.b=FF
 * @try A0+58.b=20 A0+9E.w=E000 FFE00C.w=800E
 * @mutant 0xFFD8u => 0xFFD6u
 * @mutant 0x5Au | right => 0x5Au
 * @mutant 0x0Eu) return 0u => 0x0Cu) return 0u
 */
#include "sor3_b015.h"
#include "sor3_spec.h"

SOR3_SPEC(028EC8) {
    return sor3_foe_throws_28ec8(in->a[0]) == sor3_spec_dropped();
}
