/*
 * No result. Nothing calls it but JP $010BB0, through its table, and JP $010C90, which
 * ends in it. After either JP $010BB0 jumps to JP $002C16, which writes D0, A1 and D1 before it
 * reads them, and the five that call JP $010BB0 through their tables ($0115F6, $021FEE, $02204E,
 * $022084, $02210C) take their registers back from the stack.
 * @try from 011218 A0.l=FFFFE700 FFE70C.w=68..69 FFDFC4.l=FFFFE700 FFDF00.w=5..B FFDF18.w=1
 * @try from 011218 A0.l=FFFFE700 FFE70C.w=68 FFDFC4.l=0 FFE000.w=5..B FFE018.w=3 FFE00E.w=20
 * @try from 011218 A0.l=FFFFE700 FFE70C.w=68 FFDFC4.l=FFE700 FFE000.w=8 FFE018.w=C FFDF18.w=5
 * @try from 011218 A0.l=FFFFE700 FFE70C.w=68 FFDFC4.l=FFFFE700 FFDF00.w=2 FFDF0E.w=96..9F FFDF18.w=0..C/C
 * @try from 011218 A0.l=FFFFE700 FFE70C.w=0..2/2 FFDFC4.l=FFFFE700 FFDF00.w=2..6/4 FFDF0E.w=99 FFDF18.w=2 FFDF38.w=FFF0
 * @try from 011218 A0.l=FFFFE700 FFE70C.w=68 FFDFC4.l=FFFFE700 FFDF00.w=8006 FFDF0E.w=8099 FFDF18.w=1
 * @mutant state >= 6u => state > 6u
 * @mutant state <= 0x0Au => state < 0x0Au
 * @mutant his >= 0x98u => his > 0x98u
 * @mutant his <= 0x9Eu => his < 0x9Eu
 * @mutant step[6] => step[7]
 * @mutant 2u + 8u => 8u
 */
#include "sor3_b007.h"
#include "sor3_spec.h"

SOR3_SPEC(JP010BCA) {
    sor3_jp_overlay_10bca(in->a[0]);
    return true;
}
