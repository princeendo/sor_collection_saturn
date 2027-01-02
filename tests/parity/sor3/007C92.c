/*
 * Callers read: $007DDA and $00FE36, all of D7. D2 can come to $008F04, where the low byte goes to +$CE: it
 * has the three buttons as D7 has them, or with a pad of six what it was.
 * @returns D7 D2.w
 * @try A0.l=FFFFDF00 FFFF32.b=0..1 FFFF33.b=0 FFFB16.w=2 D7.l=? x4
 * @try A0.l=FFFFE000 FFFF33.b=0..1 FFFF32.b=0 FFFB16.w=2 D7.l=? x4
 * @try FFFF32.w=0 FFFB16.w=0..A/2 D7.l=DF8FFF8F
 * @try FFFF32.w=0 FFFB16.w=0..A/2 D7.l=70
 * @try FFFF32.w=0 FFFB16.w=0..A/2 D7.l=7000
 * @try FFFF32.w=0 FFFB16.w=C..47/C D7.l=20001040
 * @try FFFF32.w=0 FFFB16.w=8..A D7.l=20
 * @mutant FFFF32 : 0xFFFF33 => FFFF33 : 0xFFFF32
 * @mutant >> 1; => >> 2;
 * @mutant /= 6u => %= 6u
 * @mutant pads >> 29 => pads >> 28
 * @mutant 3u * choice => 2u * choice
 * @mutant 0x0040u >> i => 0x0080u >> i
 * @mutant 0x4000u >> i => 0x8000u >> i
 * @mutant bits[i] + 8u => bits[i] + 9u
 * @mutant ~(uint32_t)0x7070u => ~(uint32_t)0x7000u
 */
#include "sor3_b024.h"
#include "sor3_spec.h"

SOR3_SPEC(007C92) {
    const uint32_t pads = sor3_pad_choice_007c92(in->a[0], in->d[7]);
    const bool six = sor3_r8((in->a[0] & 0xFFFFu) == 0xDF00u ? 0xFFFF32 : 0xFFFF33) != 0u;
    const uint16_t left = (uint16_t)ref->end.d[2];
    if (six ? left != (uint16_t)in->d[2] : (left & 0x7070u) != (pads & 0x7070u) || (left & ~pads) != 0u) return false;
    return pads == ref->end.d[7];
}
