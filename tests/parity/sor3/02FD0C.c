/*
 * Callers read: $02F47A goes on at $0229FC and $022A04, which reads D1; $02F9DA reads D0 only.
 * @returns D0.w D1.w
 * @try A2+40.w=0 A0+40.w=8000
 * @try A2+40.w=7000 A0+40.w=9000
 * @try A2+40.w=100 A0+40.w=FF..101 A2+44.w=100 A0+44.w=FF..101 A0+E.w=0..1 A2+E.w=2
 * @try A2+40.w=100 A0+40.w=FF..101 A2+44.w=200 A0+44.w=1F0..210/10
 * @mutant apart(x) + =>
 * @mutant apart(y) => y
 * @mutant (y < 0x8000u) << 1 => (y > 0u) << 1
 * @mutant (x < 0x8000u)) => (x <= 0x8000u))
 * @mutant (ways & 1u) << 2 => (ways & 3u) << 2
 */
#include "sor3_b016.h"
#include "sor3_spec.h"

SOR3_SPEC(02FD0C) {
    uint16_t way;
    return sor3_distance(in->a[0], in->a[2], &way) == (uint16_t)ref->end.d[0] && way == (uint16_t)ref->end.d[1];
}
