/*
 * Callers read: $017ED8 goes on at $001C44, and the five object loops ($0115F6, $021FEE, $02204E,
 * $022084, $02210C): each sets D0 anew before it reads it. None reads a flag.
 * @try from 017F68 A0+C2.l=FFFFCFFF..FFFFD001 A0+F.b=0..1
 * @try from 017F68 A0+C2.l=2FFF..3001 A0+F.b=0..1
 * @try from 017F68 A0+C2.l=CFFF..D000 A0+F.b=0..1
 * @try from 017F68 A0+C2.l=0 A0+F.b=FE..FF
 * @try from 017F68 A0+C2.l=12345
 * @mutant speed - BRAKE => speed + BRAKE
 * @mutant != 0u) return => == 1u) return
 */
#include "sor3_b010.h"
#include "sor3_spec.h"

SOR3_SPEC(0189AA) {
    (void)ref;
    sor3_foe_189aa(in->a[0]);
    return true;
}
