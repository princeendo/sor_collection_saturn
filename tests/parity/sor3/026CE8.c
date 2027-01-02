/*
 * @try FFF710.w=0..200/100 A0+40.w=1EF..1F0 A0+50.l=FFFF0000..FFFF0000
 * @try FFF710.w=FFF0 A0+40.w=10
 * @returns C
 * @mutant (uint16_t)(sor3_r16(object + 0x40u) - camera) => (uint32_t)(sor3_r16(object + 0x40u) - camera)
 * @mutant & 0x80000000u => & 0x80000001u
 * @mutant >= 0xF0u => > 0xF0u
 * @mutant 0xFFF70C, speed => 0xFFF70C, 0u
 */
#include "sor3_b014.h"
#include "sor3_spec.h"

SOR3_SPEC(026CE8) {
    return sor3_scroll_push(in->a[0]) == sor3_flag(ref, 'C');
}
