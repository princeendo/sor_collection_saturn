/*
 * @try A0+58.b=0..F0/10 A0+6A.w=FFFF A0+3C.l=12345678 A0+6F.b=FF A0+89.b=FF A0+E.w=35..36
 * @mutant & 0xCFu => & 0xDFu
 * @mutant 0x6Fu, 4u => 0x6Fu, 2u
 */
#include "sor3_b005.h"
#include "sor3_spec.h"

SOR3_SPEC(009C06) {
    (void)ref;
    sor3_player_free(in->a[0]);
    return true;
}
