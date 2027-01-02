/*
 * @try A0+70.w=E700 A0+5B.b=0..1 A0+F.b=0..1 A0+38.l=? A0+3C.l=? A0+40.l=? A0+44.l=?
 * @try A0+70.w=E700 A0+5B.b=FF A0+E.w+=1 A0+38.l=? A0+3C.l=?
 * @try A0+70.w=E700 A0+5B.b=1 A0+E.w+=2
 * @try A0+70.w=E700 A0+5B.b=1 A0+18.w=0..4
 * @try A0+70.w=E700 A0+5B.b=1 A0+C.w=0..6/2 A0+E.w=2..F A0+18.w=1
 * @try A0+70.w=E700 A0+5B.b=1 A0+C.w=8..26/2 A0+E.w=2..4/2 A0+18.w=1
 * @mutant step[2] < 0x80u => step[2] < 0xFFu
 * @mutant aside = 0u - aside; => 
 * @mutant (frame & 0x10u) == 0u => (frame & 0x10u) != 0u
 * @mutant 0xFFF0u => 0xFFF1u
 * @mutant (int8_t)step[1] => step[1]
 */
#include "sor3_b008.h"
#include "sor3_spec.h"

SOR3_SPEC(012496) {
    sor3_held_12496(in->a[0]);
    return true;
}
