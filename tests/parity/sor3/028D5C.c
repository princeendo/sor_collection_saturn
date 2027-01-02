/*
 * @returns D0.w D1.w D2.w D3.w C
 * @try A2+0.w=5..B A2+A.w=1 D2.w=9 D3.w=9
 * @try A2+0.w=57..58 A2+A.w=0..8000/8000 D2.w=9 D3.w=9
 * @try A2+0.w=8000 A2+A.w=1
 * @try A2+0.w=2 A2+A.w=1 A0+40.w=100 A2+40.w=FF..101 A0+44.w=C0 A2+44.w=BF..C1 A0+E.w=0..1 A2+E.w=2
 * @try A2+0.w=2 A2+A.w=1 A0+40.w=8000 A2+40.w=0 A0+44.w=1 A2+44.w=200..201 A0+E.w=0 A2+E.w=1..2
 * @try A2+0.w=2 A2+A.w=1 A0+44.w=8001 A2+44.w=0..1
 * @try A2+0.w=2 A2+A.w=1 A0+44.w=8001 A2+44.w=FFFF
 * @mutant now >= 0x58u => now > 0x58u
 * @mutant & 0x1FFu => & 0x3FFu
 * @mutant now == 8u => now == 9u
 * @mutant (ways & 1u) << 2 => (ways & 3u) << 2
 */
#include "sor3_b015.h"
#include "sor3_spec.h"

SOR3_SPEC(028D5C) {
    sor3_seen_t seen = {in->a[2], (uint16_t)in->d[0], (uint16_t)in->d[1], (uint16_t)in->d[2], (uint16_t)in->d[3]};
    return sor3_look_fighter_28d5c(in->a[0], in->a[2], &seen) != sor3_flag(ref, 'C')
        && seen.apart == (uint16_t)ref->end.d[0] && seen.way == (uint16_t)ref->end.d[1]
        && seen.x == (uint16_t)ref->end.d[2] && seen.y == (uint16_t)ref->end.d[3];
}
