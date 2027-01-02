/*
 * @try A0+40.w=100 A2+40.w=FF..101 A0+F.b=FE..FF
 * @try A0+40.w=8000 A2+40.w=7FFF..8001 A0+F.b=0..1
 * @mutant >= sor3_r16 => > sor3_r16
 */
#include "sor3_b013.h"
#include "sor3_spec.h"

SOR3_SPEC(022588) {
    sor3_face_other_22588(in->a[0], in->a[2]);
    return true;
}
