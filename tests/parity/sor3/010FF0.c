/*
 * Callers read: $010FA8 and, above it, $0096B0, which with the carry takes D0 and D2 as the
 * object's new place ($009708, $009724). Without it nobody reads them.
 * @returns C A1
 * @try A0+44.w=C3..C5 A0+40.w=400
 * @try A0+44.w=D4 A0+40.w=3C7..3C9
 * @try A0+44.w=D4 A0+40.w=427..429
 * @try A0+44.w=9F..A1 A0+40.w=300
 * @try A0+44.w=A4 A0+40.w=13F..141
 * @try A0+44.w=A4 A0+40.w=63F..641
 * @try A0+44.w=100..F100/8000 A0+40.w=0..F000/3000
 * @mutant from >= y => from > y
 * @mutant left >= x => left > x
 * @mutant right >= x => right > x
 * @mutant 2u * depth => depth
 * @mutant right + depth => right - depth
 * @mutant ends[0] = left => ends[0] = right
 * @mutant ends[1] = right => ends[1] = left
 */
#include "sor3_b007.h"
#include "sor3_spec.h"

SOR3_SPEC(010FF0) {
    uint16_t ends[2];
    const bool hit = sor3_edge_10ff0(in->a[0], in->a[1], ends);
    if (hit != sor3_flag(ref, 'C') || ref->end.a[1] != in->a[1] + 2u) return false;
    return !hit || (ends[0] == (uint16_t)ref->end.d[0] && ends[1] == (uint16_t)ref->end.d[2]);
}
