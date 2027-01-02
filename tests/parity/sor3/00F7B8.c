/*
 * Callers read: $007DDA, $0486AE. The row changes no register and no flag.
 * @try from 00E500 A0+0.w=2
 * @mutant (void)object; => sor3_w16(object, 1u);
 */
#include "sor3_b006.h"
#include "sor3_spec.h"

SOR3_SPEC(00F7B8) {
    (void)ref;
    sor3_player_f7b8(in->a[0]);
    return true;
}
