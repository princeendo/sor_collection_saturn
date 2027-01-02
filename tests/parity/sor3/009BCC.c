/*
 * @try A0+58.b=0..F0/10 A0+6A.w=FFFF A0+3C.l=12345678 A0+6F.b=FF A0+89.b=FF A0+E.w=35..36
 * @mutant sor3_player_free(object); =>
 * @mutant 2u); => 4u);
 */
#include "sor3_b005.h"
#include "sor3_spec.h"

SOR3_SPEC(009BCC) {
    (void)ref;
    sor3_player_stand(in->a[0]);
    return true;
}
