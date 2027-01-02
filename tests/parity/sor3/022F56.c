/*
 * @returns D0.w
 * @try A0+40.w=? FFF710.w=? x4
 * @mutant 0x80u => 0x81u
 */
#include "sor3_b013.h"
#include "sor3_spec.h"

SOR3_SPEC(022F56) {
    return sor3_view_x_22f56(in->a[0]) == (uint16_t)ref->end.d[0];
}
