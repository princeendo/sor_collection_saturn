/*
 * Callers read: $01C338 goes on by +$CE. After 7 that is $01C406, where $021C76 and $0219F4 set
 * D0-D3 anew (A2 stays the player of +$D8, which $02276A has just put there); $02276A and $022660
 * set D7 before they read it.
 * @try from 01A7A0 FFF710.w=100 A0+D8.l=FFDF00 A0+40.w=F7..F9 FFF609.b=0..1 FFDF44.w=C2 FFDF40.w=180
 * @try from 01A7A0 FFF710.w=100 A0+D8.l=FFDF00 A0+40.w=237..239 FFF609.b=FE..FF FFDF44.w=C2 FFDF40.w=180
 * @try from 01A7A0 FFF710.w=100 A0+D8.l=FFDF00 A0+40.w=0 FFF609.b=0 FFDF44.w=C1..C3 FFDF40.w=19F..1A1
 * @try from 01A7A0 FFF710.w=100 A0+D8.l=FFDF00 A0+40.w=0 FFF609.b=0 FFDF44.w=8000 FFDF40.w=8000
 * @try from 01A7A0 FFF710.w=0 A0+D8.l=FFDF00 A0+40.w=0..F000/1000 FFF609.b=0
 * @try from 01A7A0 FFF710.w=7F00..8010/10 A0+D8.l=FFDF00 A0+40.w=8000 FFF609.b=0
 * @try from 01A7A0 FFF710.w=FF80 A0+D8.l=FFDF00 A0+40.w=0..200/80 FFF609.b=0 FFDF40.w=0..200/20 FFDF44.w=C2
 * @mutant camera - 8u => camera - 7u
 * @mutant camera + 0x138u => camera + 0x137u
 * @mutant <= 0xC2u => < 0xC2u
 * @mutant 0xA0u) < => 0xA0u) <=
 * @mutant far != right => far || right
 */
#include "sor3_b011.h"
#include "sor3_spec.h"

SOR3_SPEC(01CC6E) {
    (void)ref;
    sor3_foe_1cc6e(in->a[0]);
    return true;
}
