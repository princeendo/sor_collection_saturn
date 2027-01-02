/*
 * @try A0+0.w=FFFF A0+C.w=FFFF A0+58.b=FF A0+1E.b=FF
 * @mutant sor3_w16(object + 0x0Cu, 0u); =>
 */
#include "sor3_b015.h"
#include "sor3_spec.h"

SOR3_SPEC(02DC76) {
    sor3_slot_free_29922(in->a[0]);
    return true;
}
