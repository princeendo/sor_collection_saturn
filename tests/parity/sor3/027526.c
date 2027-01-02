/*
 * @try A0+D0.w=1..2 A0+5E.w=E200 A0+58.b=FF FFE258.b=FF A0+DE.b=0 FFE26F.b=0
 * @try A0+D0.w=1 A0+5E.w=E200 A0+58.b=0..20/20 FFE258.b=0..10/10 A0+E.w=20..21
 * @try A0+D0.w=0
 * @mutant (left != 0u) => ((left & 0x8000u) == 0u && left != 0u)
 * @mutant 0xEFu, 0u => 0xFFu, 0u
 * @mutant 0x4Fu, 0x80u => 0x5Fu, 0x80u
 * @mutant 0xA80216u => 0xA00216u
 * @mutant object + 0xCEu, 0u => object + 0xCEu, 1u
 */
#include "sor3_b031.h"
#include "sor3_spec.h"

SOR3_SPEC(027526) {
    sor3_foe_lets_fly_27526(in->a[0]);
    return true;
}
