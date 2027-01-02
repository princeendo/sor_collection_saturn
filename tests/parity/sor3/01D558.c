/*
 * @try A0+D0.w=0..2 A0+B2.b=0..1 A0+E.w=35..36 A0+DE.b=FF A0+58.b=0 FFF508.b=1
 * @try A0+D0.w=8000..8001 A0+B2.b=FE..FF
 * @try A0+D0.w=0 A0+3C.l=? A0+CE.w=7
 * @mutant 0u : 0x5Cu => 0x5Cu : 0u
 * @mutant 0xDEu, 1u => 0xDEu, 3u
 * @mutant 0xFFF508, 0u => 0xFFF508, 1u
 */
#include "sor3_b011.h"
#include "sor3_spec.h"

SOR3_SPEC(01D558) {
    (void)ref;
    sor3_foe_1d558(in->a[0]);
    return true;
}
