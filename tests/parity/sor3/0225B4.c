/*
 * @try FFF710.w=100 A0+40.w=19F..1A1 A0+F.b=FE..FF
 * @try FFF710.w=100 A0+40.w=FF..100 A0+F.b=0..1
 * @try FFF710.w=1 A0+40.w=8000..8001 A0+F.b=0
 * @mutant < 0xA0 => <= 0xA0
 */
#include "sor3_b013.h"
#include "sor3_spec.h"

SOR3_SPEC(0225B4) {
    sor3_face_middle_225b4(in->a[0]);
    return true;
}
