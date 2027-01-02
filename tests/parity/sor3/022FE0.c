/*
 * @returns C
 * @try FFF710.w=100 A0+40.w=FF..100
 * @try FFF710.w=100 A0+40.w=23F..241
 * @try FFF710.w=1 A0+40.w=8000..8001
 * @mutant > 0x140u => >= 0x140u
 */
#include "sor3_b013.h"
#include "sor3_spec.h"

SOR3_SPEC(022FE0) {
    return sor3_out_of_view_22fe0(in->a[0]) == sor3_flag(ref, 'C');
}
