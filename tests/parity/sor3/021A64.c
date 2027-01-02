/*
 * @returns D0.w D1.w D2.w D3.w C
 * @try A2+0.w=0..1 D2.w=9 D3.w=9
 * @try A2+0.w=8000 A0+40.w=100 A2+40.w=FF..101 A0+44.w=100 A2+44.w=FF..101 A0+E.w=0..1 A2+E.w=2
 * @try A2+0.w=2 A0+40.w=8000 A2+40.w=0 A0+44.w=8001 A2+44.w=0..1 A0+E.w=0 A2+E.w=1..2
 * @mutant (y < 0x8000u) << 1 => (y > 0u) << 1
 * @mutant (x < 0x8000u)) => (x <= 0x8000u))
 * @mutant (ways & 1u) << 2 => (ways & 3u) << 2
 */
#include "sor3_b012.h"
#include "sor3_spec.h"

static bool same(const sor3_seen_t *seen, const replay_result_t *ref) {
    return seen->apart == (uint16_t)ref->end.d[0] && seen->way == (uint16_t)ref->end.d[1]
        && seen->x == (uint16_t)ref->end.d[2] && seen->y == (uint16_t)ref->end.d[3];
}

SOR3_SPEC(021A64) {
    sor3_seen_t seen = {in->a[2], (uint16_t)in->d[0], (uint16_t)in->d[1], (uint16_t)in->d[2], (uint16_t)in->d[3]};
    return sor3_look_21a64(in->a[0], in->a[2], &seen) != sor3_flag(ref, 'C') && same(&seen, ref);
}
