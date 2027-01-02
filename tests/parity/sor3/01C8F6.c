/*
 * Callers read: $01C082 goes on at $001C44, and the five object loops ($0115F6, $021FEE, $02204E,
 * $022084, $02210C): they set D0 anew, and no object's own code reads D4, D7 or A2 before it sets
 * them, but for a foe without a target ($0219F4 then leaves A2 as any routine left it).
 * No route ran it.
 * @try from 01BCD2 A0+CE.w=0 A0+D0.w=0..2 A0+D8.l=FFDF00 A0+48.l=? A0+44.l=?
 * @try from 01BCD2 A0+CE.w=0 A0+D0.w=20 A0+40.w=0..400/8 FFF710.w=100 A0+D8.l=FFDF00 A0+48.l=? A0+44.l=?
 * @try from 01BCD2 A0+CE.w=0 A0+D0.w=20 A0+40.w=D7..D8 FFF710.w=100
 * @try from 01BCD2 A0+CE.w=0 A0+D0.w=20 A0+40.w=260..261 FFF710.w=100
 * @try from 01BCD2 A0+CE.w=2 A0+F.b=0..1 A0+D6.w=140..180/20 A0+40.w=0..400/20 FFF710.w=100 A0+D8.l=FFDF00 A0+48.l=? A0+44.l=?
 * @try from 01BCD2 A0+CE.w=2 A0+F.b=0..1 A0+D6.w=15E..161 A0+40.w=0..400/400 FFF710.w=100 A0+D8.l=FFDF00
 * @try from 01BCD2 A0+CE.w=2 A0+F.b=0 A0+40.w=E8..E9 FFF710.w=100 A0+D8.l=FFDF00
 * @try from 01BCD2 A0+CE.w=2 A0+F.b=1 A0+40.w=258..259 FFF710.w=100 A0+D8.l=FFDF00
 * @try from 01BCD2 A0+CE.w=0 A0+D0.w=20 A0+40.w=0..F000/1000 FFF710.w=7E00..8100/80
 * @try from 01BCD2 A0+CE.w=0 A0+D0.w=20 A0+40.w=0..F000/1000 FFF710.w=0
 * @try from 01BCD2 A0+CE.w=0 A0+D0.w=20 A0+40.w=8100 FFF710.w=8100
 * @try from 01BCD2 A0+CE.w=2 A0+F.b=0..1 A0+40.w=0..FFFF/1111 FFF710.w=0..FF00/FF00 A0+D8.l=FFDF00
 * @mutant (int16_t)(uint16_t)(camera - 0x28u) => (int)(camera - 0x28u)
 * @mutant (int16_t)(uint16_t)(camera + 0x160u) => (int)(camera + 0x160u)
 * @mutant (uint16_t)(camera + 0x158u) => camera + 0x158u
 * @mutant (uint16_t)(camera - 0x18u) => camera - 0x18u
 * @mutant case 0u: carry_wait(object); => case 0u: carry_edge(object);
 * @mutant camera - 0x28u => camera - 0x27u
 * @mutant camera + 0x160u => camera + 0x15Fu
 * @mutant camera - 0x18u => camera - 0x17u
 * @mutant camera + 0x158u => camera + 0x157u
 * @mutant 0x01200000u => 0x01210000u
 * @mutant < 0x180u => < 0x17Fu
 */
#include "sor3_b011.h"
#include "sor3_spec.h"

SOR3_SPEC(01C8F6) {
    sor3_foe_carry(in->a[0]);
    return true;
}
