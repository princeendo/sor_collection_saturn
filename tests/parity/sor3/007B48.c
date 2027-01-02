/*
 * Callers read: $007648, by $007A44. It takes A2; D2 is saved.
 * @returns A2
 * @try from 00E080 FFF180.w=0..1 FFF100.w=0 FFF1D0.l=? FFF1D4.l=? FFF19F.b=FF FFF1D8.b=FF FFF1DA.w=FFFF
 * @try from 00E080 FFF180.w=1 FFF100.w=1 FFF080.w=1 FFF000.w=1 FFEF80.w=1 FFEF00.w=1 FFEE80.w=1 FFEE00.w=1 FFED80.w=1 FFED00.w=1 FFEC80.w=1 FFEC00.w=1 FFEB80.w=0..1 FFEB00.w=0
 * @try from 00E080 FFF180.w=1 FFF100.w=1 FFF080.w=1 FFF000.w=1 FFEF80.w=1 FFEF00.w=1 FFEE80.w=1 FFEE00.w=1 FFED80.w=1 FFED00.w=1 FFEC80.w=1 FFEC00.w=1 FFEB80.w=8000
 * @mutant n < 13u => n < 12u
 * @mutant 0x5Bu => 0x5Cu
 */
#include "sor3_b005.h"
#include "sor3_spec.h"

SOR3_SPEC(007B48) {
    (void)in;
    return sor3_slot_7b48() == ref->end.a[2];
}
