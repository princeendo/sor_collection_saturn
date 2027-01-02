/*
 * Callers read: $00DAC0 goes on at $02435C (Japan $02577C, then $0250CA), which sets D0-D5 before it
 * reads them, and ends in $007DDA or $0486AE before $0100FE, which sets D0 anew. Some objects' own
 * code reads D1 and D2 as the object before left them ("What the object before leaves",
 * research/m4.2-sor3-enumeration.md).
 * @try from 00E080 A0+E.w=7D..80 A0+18.w=1..A A0+16.w=0..2
 * @try from 00E080 A0+E.w=7E..7F A0+18.w=4 A0+16.w=101
 * @mutant ? -along : along => ? along : -along
 * @mutant == 1u => != 0u
 * @mutant 0x3Fu => 0x3Eu
 * @mutant place[1] => place[0]
 */
#include "sor3_b005.h"
#include "sor3_spec.h"

SOR3_SPEC(00DB38) {
    (void)ref;
    sor3_player_db38(in->a[0]);
    return true;
}
