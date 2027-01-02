/*
 * @try A0+1E.b=1 A0+58.b=0..F0/10 A0+6A.w=FFFF A0+3C.l=12345678 A0+6F.b=FF A0+89.b=FF A0+E.w=35..36
 * @try A0+1E.b=0..3
 * @mutant & 0xDFu => & 0xCFu
 * @mutant clear_bits(object + 0x58u, 0x80u); =>
 */
#include "sor3_b005.h"
#include "sor3_spec.h"

SOR3_SPEC(00C8D2) {
    (void)ref;
    sor3_player_c8d2(in->a[0]);
    return true;
}
