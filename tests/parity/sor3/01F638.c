/*
 * @try FFF710.w=100 A0+40.w=27F..281 A0+E.w=35..36 A0+48.l=?
 * @try FFF710.w=8000 A0+40.w=7FFF..8181/182
 * @try FFF710.w=0 A0+40.w=0..F000/1000
 * @mutant < 0x180 => <= 0x180
 * @mutant 0x110u => 0x111u
 * @mutant 0x0Eu, 0u => 0x0Eu, 1u
 */
#include "sor3_b011.h"
#include "sor3_spec.h"

SOR3_SPEC(01F638) {
    (void)ref;
    sor3_foe_1f638(in->a[0]);
    return true;
}
