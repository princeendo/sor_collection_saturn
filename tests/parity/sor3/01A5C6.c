/*
 * Callers read: $018DD2, nothing. The step 2 reads the holder at +$60 without a guard, if bit 4 of +$58 says
 * that he is held.
 * @try A0+CE.w=0 A0+D0.w=0..1 A0+E.w=FFFE..FFFF A0+3C.l=12345678
 * @try A0+CE.w=0 A0+D0.w=8000
 * @try A0+CE.w=2 A0+58.b=10 A0+60.w=E000 FFE040.w=1234 A0+E.w=FFFE..FFFF
 * @try A0+CE.w=2 A0+58.b=EF A0+18.w=0..5 A0+4C.l=FFFFE000 A0+3C.l=12345
 * @try A0+CE.w=4 A0+6.w=FFBF..FFC1
 * @try A0+CE.w=4 A0+6.w=7FFF..8000 FFE200.w=1234 FFE27E.w=5
 * @mutant >= -0x40 => > -0x40
 * @mutant == 4u || => == 3u ||
 * @mutant + 0x18u) == 1u) return; => + 0x18u) == 2u) return;
 * @mutant x + 0x20u : x - 0x20u => x - 0x20u : x + 0x20u
 * @mutant 0xFFFFE200u => 0xFFFFE280u
 * @mutant + 0x4000u); => + 0x2000u);
 */
#include "sor3_b028.h"
#include "sor3_spec.h"

SOR3_SPEC(01A5C6) {
    sor3_foe_1a5c6(in->a[0]);
    return true;
}
