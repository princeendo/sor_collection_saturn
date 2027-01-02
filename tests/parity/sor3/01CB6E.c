/*
 * Callers read: $01C082 goes on at $001C44, and the five object loops ($0115F6, $021FEE, $02204E,
 * $022084, $02210C): each sets D0 anew before it reads it. None reads a flag.
 * @try from 01A7A0 A0+CE.w=0..4/2 A0+D4.w=0..1 A0+D0.w=0..1 A0+1E.b=0..1 A0+E.w=35..36
 * @try from 01A7A0 A0+CE.w=0 A0+D4.w=8000..8001
 * @try from 01A7A0 A0+CE.w=4 A0+D0.w=8000..8001
 * @try from 01A7A0 A0+CE.w=2 A0+1E.b=FE..FF
 * @mutant 0x34u => 0x36u
 * @mutant 0xA5u => 0xA4u
 * @mutant 0xCEu, 4u => 0xCEu, 2u
 * @mutant 0xFFF60D, 1u => 0xFFF60D, 2u
 */
#include "sor3_b011.h"
#include "sor3_spec.h"

SOR3_SPEC(01CB6E) {
    (void)ref;
    sor3_foe_1cb6e(in->a[0]);
    return true;
}
