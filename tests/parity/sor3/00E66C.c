/*
 * @try from 00E500 A0+0.w=2
 * @mutant (void)object; => sor3_w16(object, 1u);
 */
#include "sor3_b006.h"
#include "sor3_spec.h"

SOR3_SPEC(00E66C) {
    (void)ref;
    sor3_player_e66c(in->a[0]);
    return true;
}
