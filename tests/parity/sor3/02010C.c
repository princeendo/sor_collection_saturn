/*
 * @try A0+48.b=7F..80 A0+F.b=0..1
 * @try A0+48.b=0..FF/FF A0+F.b=FE..FF
 * @mutant 0x80u) == 0u => 0x80u) != 0u
 */
#include "sor3_b012.h"
#include "sor3_spec.h"

SOR3_SPEC(02010C) {
    sor3_foe_face_way_2010c(in->a[0]);
    return true;
}
