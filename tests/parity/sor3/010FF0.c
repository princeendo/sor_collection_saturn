/*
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
 */
#include "sor3_b007.h"
#include "sor3_spec.h"

SOR3_SPEC(010FF0) {
    const bool hit = sor3_edge_10ff0(in->a[0], in->a[1]);
    return hit == sor3_flag(ref, 'C') && ref->end.a[1] == in->a[1] + 2u;
}
