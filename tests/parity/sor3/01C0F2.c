/*
 * Callers read: $01C082 goes on at $001C44, and the five object loops ($0115F6, $021FEE, $02204E,
 * $022084, $02210C): they set D0 and A1 anew, and no object's own code reads D1 or A2 before it sets
 * them, but for a foe without a target ($0219F4 then leaves D1-D3 and A2 as any routine left them).
 * @try from 01A7A0 A0+DF.b=0..7 A0+E.w=35..36 A0+A.w=FFFF
 * @try from 01A7A0 A0+DF.b=FF A0+1E.b=10 A0+5A.b=8 A0+58.b=80 A0+DE.b=0
 * @try from 01A7A0 A0+DF.b=0 A0+1E.b=FF A0+5A.b=FF A0+C4.l=? A0+C8.l=? A0+CC.l=?
 * @mutant <= 0xCCu => <= 0xCAu
 * @mutant 0x7FFFu => 0xFFFFu
 * @mutant 0xF7u => 0xFFu
 * @mutant 0xFFF509 => 0xFFF50A
 */
#include "sor3_b011.h"
#include "sor3_spec.h"

SOR3_SPEC(01C0F2) {
    (void)ref;
    sor3_foe_1c0f2(in->a[0]);
    return true;
}
