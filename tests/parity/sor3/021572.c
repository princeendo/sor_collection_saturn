/*
 * @try A0+1E.b=FF A0+5B.b=FF A0+6F.b=FF A0+5A.b=FF A0+58.b=FF
 * @mutant sor3_w8(object + 0x6Fu, 0u); =>
 */
#include "sor3_b012.h"
#include "sor3_spec.h"

SOR3_SPEC(021572) {
    sor3_object_end_21572(in->a[0]);
    return true;
}
