/*
 * Callers read: $015760, nothing.
 * @try A0+58.b=FF A0+1E.b=FF A0+E.w=0 FF0000.w=F801 FF0FFE.w=FFFF FF17FE.w=812
 * @mutant & 0x7FFu => & 0x3FFu
 * @mutant MAP + 0x40u * block => MAP + 0x42u * block
 * @mutant {SHAPE_6, k_dots_6, 0x1FFu} => {SHAPE_6, k_dots_6, 0x1FEu}
 */
#include "sor3_b027.h"
#include "sor3_spec.h"

SOR3_SPEC(016E72) {
    sor3_shape_start_16e72(in->a[0]);
    return true;
}
