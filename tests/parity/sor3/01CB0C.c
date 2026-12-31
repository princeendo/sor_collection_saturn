/*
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
