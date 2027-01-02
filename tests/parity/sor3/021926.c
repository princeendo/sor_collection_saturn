/*
 * @try A0+58.b=0..7F/7F FFF680.w=1234 A0+7C.b=5 A0+7E.b=0
 * @mutant 0x0Cu => 0x0Eu
 * @mutant 0x18u => 0x19u
 * @mutant 0x80u => 0x40u
 * @mutant sor3_w16(0xFFF680u, 0u); =>
 */
#include "sor3_b029.h"
#include "sor3_spec.h"

SOR3_SPEC(021926) {
    sor3_wall_hit_21926(in->a[0]);
    return true;
}
