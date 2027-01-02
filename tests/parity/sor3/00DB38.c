/*
 * Callers read: $00DAC0 goes on at $02435C (Japan $02577C, then $0250CA), which sets D0-D5 before it
 * reads them, and ends in $007DDA or $0486AE before $0100FE, which sets D0 anew. No player's or
 * object's own code reads D1 or D2 before it sets them, but for the leftovers of any routine that
 * $008F28 stores (D2) and $0219F4 lets through for a foe without a target.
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
