/*
 * @try FFF520.b=0..1 FFF710.w=100 A0+40.w=11F..121
 * @try FFF520.b=80 FFF710.w=100 A0+40.w=20F..211
 * @try FFF520.b=1 FFF710.w=FFF0 A0+40.w=F..11
 * @try FFF520.b=1 FFF710.w=FFF0 A0+40.w=7FFF..8001
 * @try FFF520.b=1 FFF710.w=7F00 A0+40.w=7F00
 * @mutant 0x20u => 0x21u
 * @mutant 0x110u => 0x10Fu
 */
#include "sor3_b013.h"
#include "sor3_spec.h"

SOR3_SPEC(021F20) {
    sor3_keep_in_view_21f20(in->a[0]);
    return true;
}
