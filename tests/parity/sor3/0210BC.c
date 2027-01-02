/*
 * @try A0+D8.l=FFFFE000 A0+40.w=100 FFE040.w=FF..101 A0+E.w=FFFE..FFFF
 * @try A0+D8.l=FFFFE000 A0+40.w=8000 FFE040.w=7FFF..8001 A0+E.w=0..1
 * @try A0+D8.l=0 A0+E.w=0..1
 * @try A0+D8.l=FFFFE000 A0+40.w=8001 FFE040.w=1 A0+E.w=0..1
 * @mutant 0x8000u) == 0u) => 0x8000u) != 0u)
 * @mutant other + 0x40u => other + 0x44u
 */
#include "sor3_b012.h"
#include "sor3_spec.h"

SOR3_SPEC(0210BC) {
    sor3_face_target_210bc(in->a[0]);
    return true;
}
