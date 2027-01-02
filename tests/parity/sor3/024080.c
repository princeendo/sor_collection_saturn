/*
 * @try FFF574.b=0..80/80
 * @try FFF574.b=0 FFFA40.l=? FFFAC0.l=? A0+A.w=?
 * @mutant sor3_w8(0xFFF50C, 0u) => sor3_w16(0xFFF50C, 0u)
 * @mutant 0, 0x20u); => 0, 0x21u);
 * @returns C
 * @mutant 0x20) & 0xFFFF], 0 => 0x40) & 0xFFFF], 0
 * @mutant 0xFFF50C, 0u => 0xFFF50D, 0u
 */
#include "sor3_b014.h"
#include "sor3_spec.h"

SOR3_SPEC(024080) {
    return sor3_flash_busy(in->a[0]) == sor3_flag(ref, 'C');
}
