/*
 * @try D1.w=0..3 A0+E.w=FFFE..FFFF
 * @try D1.w=FFFE..FFFF A0+E.w=0..1
 * @mutant way & 1u => way & 3u
 */
#include "sor3_b012.h"
#include "sor3_spec.h"

SOR3_SPEC(0210F2) {
    sor3_face_way_210f2(in->a[0], (uint16_t)in->d[1]);
    return true;
}
