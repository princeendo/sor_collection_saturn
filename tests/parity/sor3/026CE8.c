/*
 * @try FFF710.w=0..200/100 A0+40.w=1EF..1F0 A0+50.l=FFFF0000..FFFF0000
 * @returns C
 * @mutant >= 0xF0u => > 0xF0u
 * @mutant 0xFFF70C, speed => 0xFFF70C, 0u
 */
#include "sor3_b014.h"
#include "sor3_spec.h"

SOR3_SPEC(026CE8) {
    return sor3_scroll_push(in->a[0]) == sor3_flag(ref, 'C');
}
