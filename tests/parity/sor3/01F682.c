/*
 * @try A0+3C.l=FFBDFFFF..FFBE0001 A0+4C.l=20000
 * @try A0+3C.l=7FFFFFFF A0+4C.l=0..1
 * @try A0+3C.l=FF000000 A0+4C.l=20000
 * @mutant < -0x400000 => <= -0x400000
 * @mutant 0x400044u => 0x400040u
 * @mutant 0xB4u => 0xB5u
 */
#include "sor3_b011.h"
#include "sor3_spec.h"

SOR3_SPEC(01F682) {
    (void)ref;
    sor3_foe_1f682(in->a[0]);
    return true;
}
