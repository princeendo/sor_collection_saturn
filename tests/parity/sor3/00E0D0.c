/*
 * @try FFFB02.l=20005 A0+5C.w=0 A0+58.b=80 A0+3C.w=FFDF..FFE1 A0+E.w=35..36
 * @try FFFB02.l=20005 A0+5C.w=0 A0+58.b=FF A0+3C.w=8000 A0+E.w=35..36
 * @try FFFB02.l=20005 A0+5C.w=0 A0+58.b=0..80/80 A0+3C.w=7FFF
 * @try FFFB02.l=20004..20006 A0+5C.w=0..1 A0+58.b=80 A0+3C.w=FF00
 * @try FFFB02.l=5 A0+5C.w=0 A0+58.b=80 A0+3C.w=FF00
 * @try FFFB02.l=20005 A0+5C.w=0 A0+58.b=7F A0+3C.w=FF00
 * @mutant >= -0x20 => > -0x20
 * @mutant 0x44u => 0x40u
 * @mutant ? 1u : 0u => ? 0u : 1u
 */
#include "sor3_b005.h"
#include "sor3_spec.h"

SOR3_SPEC(00E0D0) {
    (void)ref;
    sor3_player_e0d0(in->a[0]);
    return true;
}
