/*
 * Callers read: $01438A and $015366, nothing: both set A1 and D0 anew.
 * @try A0+C6.b=0..60/20 A0+E.w=0..1
 * @try A0+C6.b=9F A0+E.w=1
 * @mutant 0xC6u) & 0x40u => 0xC6u) & 0x20u
 * @mutant aside -= 0x8000u => aside += 0x8000u
 */
#include "sor3_b027.h"
#include "sor3_spec.h"

SOR3_SPEC(01661A) {
    sor3_foe_jump_1661a(in->a[0], in->a[1]);
    return true;
}
