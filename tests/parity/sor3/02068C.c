/*
 * @try A0+40.w=FF..101 A2+40.w=100 A0+F.b=FE..FF
 * @try A0+40.w=7FFF..8001 A2+40.w=7FFF..8000 A0+F.b=0..1
 * @mutant <= (int16_t) => < (int16_t)
 */
#include "sor3_b012.h"
#include "sor3_spec.h"

SOR3_SPEC(02068C) {
    sor3_foe_face_2068c(in->a[0], in->a[2]);
    return true;
}
