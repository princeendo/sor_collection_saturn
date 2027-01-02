/*
 * @try A0+8C.w=2 A0+F.b=0..1 A0+50.l=12345 A0+4C.l=FFFFBFFF..FFFFC000 A0+3C.l=0
 * @try A0+8C.w=3 A0+F.b=FE..FF A0+50.l=12345 A0+4C.l=10000 A0+3C.l=FFFEFFFF..FFFF0000 A0+6F.b=80 A0+58.b=FF
 * @try A0+8C.w=8001 A0+4C.l=10000 A0+3C.l=0 A0+6F.b=0 A0+E.w=20..21
 * @mutant (uint16_t)(0u - less) : less => less : (uint16_t)(0u - less)
 * @mutant 0x7Fu, 4u => 0xFFu, 4u
 * @mutant 0xFFFE4000u : 0xFFFE0000u => 0xFFFE4000u : 0xFFFE4000u
 * @mutant (int16_t)less >> 1 => less >> 1
 * @mutant 0x1509u => 0x1508u
 * @mutant 0xFF881Du, 1u => 0xFF881Du, 2u
 * @mutant + 0x59u, 3u => + 0x59u, 2u
 */
#include "sor3_b031.h"
#include "sor3_spec.h"

SOR3_SPEC(026D44) {
    sor3_foe_bounces_26d44(in->a[0]);
    return true;
}
