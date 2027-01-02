/*
 * @try D1.w=0..3 A0+E.w=FFFE..FFFF
 * @try D1.w=FFFE..FFFF A0+E.w=0..1
 * @mutant object, way => object, way >> 1
 */
#include "sor3_b015.h"
#include "sor3_spec.h"

SOR3_SPEC(02FBC4) {
    sor3_face_way_2f1ae(in->a[0], (uint16_t)in->d[1]);
    return true;
}
