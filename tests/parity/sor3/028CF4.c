/*
 * The carry is always clear, so what its caller does with it set ($028E96) never happens.
 * @returns D0.w C
 * @try A2+40.w=100 A0+40.w=100 A2+44.w=FD..103 A0+44.w=100 A2+0.w=2
 * @try A2+40.w=EF..F1 A0+40.w=100 A2+44.w=F0..110/20 A0+44.w=100 A2+0.w=2
 * @try A2+40.w=10F..111 A0+40.w=100 A2+44.w=F0..110/20 A0+44.w=100 A2+0.w=2
 * @try A2+40.w=80..180/80 A0+40.w=100 A2+44.w=FD..FE A0+44.w=100 A2+0.w=2
 * @try A2+40.w=80..180/80 A0+40.w=100 A2+44.w=F0..110/20 A0+44.w=100 A2+0.w=2
 * @try A2+0.w=0
 * @mutant seen.y <= 2u => seen.y < 2u
 * @mutant ? 4u : right => ? 0u : right
 * @mutant ? 2u : 6u => ? 6u : 2u
 * @mutant ? 1u : 7u => ? 7u : 1u
 * @mutant ? 3u : 5u => ? 5u : 3u
 * @mutant &seen)) return 4u => &seen)) return 0u
 * @mutant != 0u) return seen.x <= 0x10u => != 0u) return seen.x < 0x10u
 * @mutant     return seen.x <= 0x10u ? 0u =>     return seen.x < 0x10u ? 0u
 */
#include "sor3_b031.h"
#include "sor3_spec.h"

SOR3_SPEC(028CF4) {
    return sor3_step_to_28cf4(in->a[0], in->a[2]) == (uint16_t)ref->end.d[0] && !sor3_flag(ref, 'C');
}
