/*
 * Callers read: $01CCD8, the kind's handler, nothing. +$C2 is set by the step 4 before the step 6 reads it.
 * @try A0+CE.w=0 FF8894.w=AF..B1 A0+1E.b=0
 * @try A0+CE.w=2 FF889C.l=0 A0+A.w=FFFF
 * @try A0+CE.w=2 FF889C.l=1..2 A0+44.l=0
 * @try A0+CE.w=2 FF889C.l=10000 A0+44.l=0
 * @try A0+CE.w=4 A0+D0.w=0..1 A0+1E.b=FF A0+7E.w=1234
 * @try A0+CE.w=6 FF886C.w=0..1 A0+C2.w=EB80 A0+5A.b=0 A0+1E.b=0
 * @try A0+CE.w=8 A0+D0.w=0..1
 * @try A0+CE.w=A A0+E.w=FFFE..FFFF
 * @mutant != 0xB0u => != 0xB1u
 * @mutant - down); => + down);
 * @mutant i < 0x80u => i < 0x7Cu
 * @mutant 0x1910u => 0x1210u
 * @mutant COPY + 0x0Cu, 0x94u => COPY + 0x0Cu, 0x95u
 * @mutant 0xD0u, 0x28u => 0xD0u, 0x29u
 */
#include "sor3_b028.h"
#include "sor3_spec.h"

SOR3_SPEC(01D2A2) {
    sor3_foe_1d2a2(in->a[0]);
    return true;
}
