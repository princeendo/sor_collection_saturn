/*
 * Callers read: $013F86, the kinds' handler, nothing.
 * @try A0+1E.b=FE..FF A0+CD.b=1 A0+4C.l=10000 A0+BC.l=0 A0+3C.l=0 A0+44.w=62..65
 * @try A0+1E.b=FE A0+CD.b=0..2/2 A0+4C.l=10000 A0+BC.l=0 A0+3C.l=0 A0+44.w=86..89
 * @try A0+1E.b=FE A0+CD.b=0..1 A0+4C.l=10000 A0+BC.l=0 A0+3C.l=FFF00000 A0+44.w=8000
 * @try A0+1E.b=FF A0+CD.b=1 A0+4C.l=FFFF0000..FFFF0001 A0+BC.l=0..10000/10000 A0+44.w=100
 * @mutant line <= 0x64u => line < 0x64u
 * @mutant (int16_t)line <= 0x88 => (int16_t)line < 0x88
 * @mutant 0xCDu) == 1u => 0xCDu) == 0u
 * @mutant 0x342u => 0x341u
 */
#include "sor3_b027.h"
#include "sor3_spec.h"

SOR3_SPEC(015EDA) {
    sor3_foe_15eda(in->a[0]);
    return true;
}
