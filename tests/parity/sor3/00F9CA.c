/*
 * @returns D7.w
 * @try A0+0.w=1..3 A0+C.w=0..C/2 A0+C0.b=0..1 A0+C1.b=1..2 D0.l=4 D7.w=FFFF
 * @try A0+0.w=2 A0+C.w=4..A/2 A0+C0.b=0..1 D0.w=0..7 D7.w=FFFF
 * @try A0+0.w=2 A0+C.w=4..A/2 A0+C0.b=1..31/4 A0+C1.b=0 D6.w=1..F A0+F.b=0
 * @mutant skip - 1u => skip
 * @mutant return skip - 1u => return 0u
 * @mutant pressed & 4u => pressed & 2u
 * @mutant left == 0u => left == 1u
 * @mutant [3] = {sor3_input_back => [6] = {sor3_input_back
 */
#include "sor3_b006.h"
#include "sor3_spec.h"

SOR3_SPEC(00F9CA) {
    uint16_t held = (uint16_t)in->d[7];
    const unsigned skip = sor3_player_input(in->a[0], in->d[0], (uint16_t)in->d[6], &held);
    return skip == sor3_spec_dropped() && held == (uint16_t)ref->end.d[7];
}
