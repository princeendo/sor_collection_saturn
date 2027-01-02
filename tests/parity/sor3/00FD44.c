/*
 * Callers read: $00F9CA, then $00F930, $00F7BA and $007DDA. They take D7; D1 is set anew in each of
 * these rows and at $00F81C, and the players' states read only what they set.
 * @returns D7.w
 * @mutant return 2u => return 1u
 * @mutant MOVES) | move => MOVES) + move
 * @try from 00F9CA D6.w=0..F A0+F.b=0..1 A0+C0.b=1..31/4 D7.w=FFFF
 * @try from 00F9CA D6.w=FFFF A0+F.b=FE..FF A0+C0.b=1..31/4 D7.w=ABCD A0+B5.b=F0
 * @mutant & back(object) => & ahead(object)
 * @mutant done(object, 2u) => done(object, 4u)
 */
#include "sor3_b006.h"
#include "sor3_spec.h"

SOR3_SPEC(00FD44) {
    uint16_t held = (uint16_t)in->d[7];
    const unsigned skip = sor3_input_back_up(in->a[0], (uint16_t)in->d[6], &held);
    return skip == sor3_spec_dropped() && held == (uint16_t)ref->end.d[7];
}
