/*
 * Callers read: $01C082 goes on at $001C44, and the five object loops ($0115F6, $021FEE, $02204E,
 * $022084, $02210C): some objects' own code reads A2 as the object before left it ("What the object
 * before leaves", research/m4.2-sor3-enumeration.md).
 * No route ran it.
 * @try from 01BCD2 A0+D4.w=0..2 A0+D8.l=FFDF00 A0+48.l=? A0+44.l=? A0+5A.b=? A0+C8.b=? A0+DE.b=? A0+58.b=? x20
 * @mutant & 0xFEu =>
 * @mutant & 0x7Fu =>
 * @mutant state(object, 0x28u => state(object, 0x26u
 */
#include "sor3_b011.h"
#include "sor3_spec.h"

SOR3_SPEC(01CB0C) {
    sor3_foe_carried(in->a[0]);
    return true;
}
