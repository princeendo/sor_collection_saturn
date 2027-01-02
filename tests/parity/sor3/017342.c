/*
 * Callers read: $0157AA, $015892, $015A10 and $017330, nothing.
 * @try A0+16.w=0..2 A0+1E.b=0
 * @try FFF818.w=0..18/8 FFF83E.l=0..8
 * @try FFF872.w=0..1F
 * @mutant left == 0u => left == 1u
 * @mutant 16u * ((eighths + 1u) / 2u) - bits => 16u * ((eighths + 1u) / 2u) + bits
 * @mutant 8u * eighths + bits => 16u * eighths + bits
 */
#include "sor3_b027.h"
#include "sor3_spec.h"

SOR3_SPEC(017342) {
    sor3_shape_rest_17342(in->a[0]);
    return true;
}
