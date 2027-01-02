/*
 * @try FFF609.b=0..8 D1.w=0..1 A0+E.w=FFFE..FFFF
 * @try FFF609.b=F8 D1.w=FFFE..FFFF A0+E.w=0..1
 * @mutant & 7u => & 3u
 */
#include "sor3_b013.h"
#include "sor3_spec.h"

SOR3_SPEC(022D4E) {
    sor3_face_way_slow(in->a[0], (uint16_t)in->d[1]);
    return true;
}
