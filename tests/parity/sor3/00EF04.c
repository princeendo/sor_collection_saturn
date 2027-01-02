/*
 * Callers read: $00EE08 and $00EEF2's way. $00EF14, $00F198 and $007DDA set D0, D1 and D5 before
 * they read them.
 * @try from 00E500 A0+68.w=0..4/2 A0+6A.w=0..1C/2 FF8819.b=0..1
 * @try from 00E500 A0+68.w=1..3 A0+F1.b=3 A0+F2.b=7 A0+F3.b=9 FF8819.b=80
 * @try from 00E500 A0+68.w=2 A0+F2.b=? A0+6A.w=8 x3
 * @mutant 0x18u : 0x42u => 0x42u : 0x18u
 * @mutant == 0u ? 0x61800003u => != 0u ? 0x61800003u
 * @mutant + 0x86B5u => + 0x86B4u
 * @mutant (column >> 1) => column
 */
#include "sor3_b006.h"
#include "sor3_spec.h"

SOR3_SPEC(00EF04) {
    (void)ref;
    sor3_name_letter_draw(in->a[0]);
    return true;
}
