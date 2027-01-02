/*
 * Callers read: $013F86, the kinds' handler, nothing.
 * @try A0+CE.w=0 FFF676.w=0..1 A0+CC.w=4..6
 * @try A0+CE.w=0 FFF676.w=8000..8001 A0+CC.w=5
 * @try A0+CE.w=2..4/2 A0+D0.w=0..1 FF8816.b=0 FFF60D.b=0
 * @mutant != 5u => != 4u
 * @mutant NOISE, 0x18u => NOISE, 0x17u
 * @mutant 0xFF0230u => 0xFF0231u
 */
#include "sor3_b027.h"
#include "sor3_spec.h"

SOR3_SPEC(01619C) {
    sor3_foe_1619c(in->a[0]);
    return true;
}
