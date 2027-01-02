/*
 * Callers read: $01CCD8, the kind's handler, nothing.
 * @try A0+C0.w=0..1 A0+D0.w=0..1 A0+D4.w=0..1 A0+B0.w=E200 FFE21E.b=0..1
 * @try A0+C0.w=8 A0+D0.w=0 A0+D4.w=5 FFF608.w=0..1 A0+E.w=FFFE..FFFF
 * @try A0+C0.w=8000 A0+D0.w=8000..8001 A0+D4.w=8000..8001 A0+B0.w=E200 FFE21E.b=FE..FF
 * @mutant 0xC0u, 0x46u => 0xC0u, 0x47u
 * @mutant != 0u ? 6u : 0x34u => != 0u ? 0x34u : 6u
 * @mutant 0xA0u); => 0xA1u);
 * @mutant & 1u) == 0u) return; => & 2u) == 0u) return;
 */
#include "sor3_b028.h"
#include "sor3_spec.h"

SOR3_SPEC(01D4C2) {
    sor3_foe_1d4c2(in->a[0]);
    return true;
}
