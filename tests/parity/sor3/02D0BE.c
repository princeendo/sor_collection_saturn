/*
 * @try A0+38.l=12345678 A0+40.l=FEDCBA98 A0+E.w=FFFE..FFFF A0+58.b=FF
 * @mutant 0x14u => 0x15u
 */
#include "sor3_b015.h"
#include "sor3_spec.h"

SOR3_SPEC(02D0BE) {
    sor3_foe_lies_2d0be(in->a[0]);
    return true;
}
