/*
 * @returns D0.w D1.w D2.w D3.w A2 C
 * @try A0+D8.l=0 D0.l=12345678 D1.w=9 D2.w=9 D3.w=9
 * @try A0+D8.l=FFFFE000 FFE000.w=0..57/57 A0+DC.w=5
 * @try A0+D8.l=FFFFE000 FFE000.w=58..8058/8000 A0+DC.w=5
 * @try A0+D8.l=FFFFE000 FFE000.w=2 A0+40.w=100 FFE040.w=FF..101 A0+44.w=100 FFE044.w=FF..101 A0+E.w=0..1 FFE00E.w=2
 * @try A0+D8.l=FFFFE000 FFE000.w=2 A0+40.w=8000 FFE040.w=0 A0+44.w=8001 FFE044.w=0..1 A0+E.w=0 FFE00E.w=1..2
 * @mutant < 0x58u => <= 0x58u
 * @mutant sor3_w16(object + 0xDCu, 0u); =>
 */
#include "sor3_b012.h"
#include "sor3_spec.h"

static bool same(const sor3_seen_t *seen, const replay_result_t *ref) {
    return seen->apart == (uint16_t)ref->end.d[0] && seen->way == (uint16_t)ref->end.d[1]
        && seen->x == (uint16_t)ref->end.d[2] && seen->y == (uint16_t)ref->end.d[3];
}

SOR3_SPEC(0219F4) {
    sor3_seen_t seen = {in->a[2], (uint16_t)in->d[0], (uint16_t)in->d[1], (uint16_t)in->d[2], (uint16_t)in->d[3]};
    return sor3_target_219f4(in->a[0], &seen) != sor3_flag(ref, 'C') && same(&seen, ref) && seen.who == ref->end.a[2];
}
