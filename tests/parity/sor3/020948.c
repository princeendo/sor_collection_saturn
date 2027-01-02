/*
 * @try A0+40.w=100 A2+40.w=EF..121 A0+44.w=C0 A2+44.w=C0
 * @try A0+40.w=100 A2+40.w=100 A0+44.w=C0 A2+44.w=AF..D1
 * @try A0+40.w=100 A2+40.w=F0 A0+44.w=C0 A2+44.w=CF A2+F.b=0..3 A0+F.b=0..1
 * @try A0+40.w=100 A2+40.w=10F A0+44.w=C0 A2+44.w=B0 A0+58.b=0..FF/FF A2+58.b=0..FF/FF A2+F.b=FE..FF A2+E.b=80
 * @mutant sor3_r16(object + 0x40u) + 0x10u) >= 0x20u => sor3_r16(object + 0x40u) + 0x10u) > 0x20u
 * @mutant sor3_r16(object + 0x44u) + 0x10u) >= 0x20u => sor3_r16(object + 0x44u) + 0x11u) >= 0x20u
 * @mutant (way ^ 1u) => way
 */
#include "sor3_b012.h"
#include "sor3_spec.h"

SOR3_SPEC(020948) {
    sor3_foe_grab_20948(in->a[0], in->a[2]);
    return true;
}
