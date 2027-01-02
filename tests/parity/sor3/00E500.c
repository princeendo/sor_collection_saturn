/*
 * @try A0+1E.b=0..2
 * @try FFEA1E.b=FF FFEA9E.b=FF A0+1E.b=FD
 * @mutant 0xFFEA1E : 0xFFEA9E => 0xFFEA9E : 0xFFEA1E
 * @mutant | 2u => | 3u
 */
#include "sor3_b006.h"
#include "sor3_spec.h"

SOR3_SPEC(00E500) {
    (void)ref;
    sor3_player_e500(in->a[0]);
    return true;
}
