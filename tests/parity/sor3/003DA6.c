/*
 * @try A5+6C.b=7F..80 A5+6E.b=7E..81
 * @try A5+6C.b=32..35 A5+6E.b=32..36
 * @try A5+6C.b=0..8 A5+6E.b=0..1
 * @try A5+6C.b=10 A5+6E.b=FF
 * @try A5+8A.w=8..A FF8819.b=0..1 D2.w=106
 * @try A5+8A.w=FFFF FF8819.b=80 D2.w=8130
 * @mutant shown > health ? => shown < health ?
 * @mutant lives > 9u => lives >= 9u
 * @mutant more && sor3_edition != SOR3_JP => more
 * @mutant shown >> 2, => shown >> 1,
 * @mutant 4u * CELLS ? shown => 4u * CELLS - 1u ? shown
 * @mutant (part != 0u ? 1u : 0u) => 1u
 * @mutant if (part != 0u) put => if (part > 1u) put
 */
#include "sor3_b004.h"
#include "sor3_spec.h"

SOR3_SPEC(003DA6) {
    sor3_player_bar(in->a[5], (uint16_t)in->d[2]);
    return true;
}
