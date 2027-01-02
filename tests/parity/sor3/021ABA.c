/*
 * @returns D0.w D1.w D2.w D3.w
 * @try A0+40.w=100 D2.w=FF..101 A0+44.w=C0 D3.w=BF..C1
 * @try A0+40.w=8000 D2.w=0..1 A0+44.w=8001 D3.w=0..2
 * @mutant (y < 0x8000u) << 1 => (y <= 0x8000u) << 1
 * @mutant (x < 0x8000u)) => (x > 0u))
 */
#include "sor3_b013.h"
#include "sor3_spec.h"

SOR3_SPEC(021ABA) {
    sor3_seen_t seen = {0u, 0u, 0u, (uint16_t)in->d[2], (uint16_t)in->d[3]};
    sor3_look_place_21aba(in->a[0], &seen);
    return seen.apart == (uint16_t)ref->end.d[0] && seen.way == (uint16_t)ref->end.d[1]
        && seen.x == (uint16_t)ref->end.d[2] && seen.y == (uint16_t)ref->end.d[3];
}
