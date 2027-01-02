/*
 * @returns C
 * @try A0+F.b=0..3 A2+F.b=0..3
 * @mutant & 1u => & 3u
 */
#include "sor3_b013.h"
#include "sor3_spec.h"

SOR3_SPEC(022554) {
    return sor3_face_apart_22554(in->a[0], in->a[2]) == sor3_flag(ref, 'C');
}
