/*
 * @returns C A1 D5
 * @try D1.w=C3..C5 D0.w=400
 * @try D1.w=D4 D0.w=3C7..3C9
 * @try D1.w=D4 D0.w=427..429
 * @try D1.w=9F..A1 D0.w=300
 * @try D1.w=A4 D0.w=13F..141
 * @try D1.w=A4 D0.w=63F..641
 * @try D1.w=100..F100/8000 D0.w=0..F000/3000
 * @mutant beyond(line, x, y, ends) => beyond(line, y, x, ends)
 * @mutant ? 1u => ? 2u
 * @mutant left >= x => left > x
 */
#include "sor3_b007.h"
#include "sor3_spec.h"

SOR3_SPEC(0110A6) {
    const unsigned leave = sor3_edge_110a6(in->a[1], (uint16_t)in->d[0], (uint16_t)in->d[1]);
    if (leave != sor3_spec_dropped() || (leave != 0u) != sor3_flag(ref, 'C')) return false;
    return ref->end.d[5] == (in->d[5] | 2u * leave) && ref->end.a[1] == in->a[1] + 2u;
}
