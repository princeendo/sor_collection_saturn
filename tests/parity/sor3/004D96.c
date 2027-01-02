/*
 * @try FFF72A.w=0..1
 * @try FFF72A.w=8000
 * @mutant 0x0Au => 0x0Bu
 * @mutant sor3_w32(object + 0x3Cu => sor3_w16(object + 0x3Cu
 * @mutant 0xFFF72A) != 0u => 0xFFF72A) == 1u
 */
#include "sor3_b004.h"
#include "sor3_spec.h"

SOR3_SPEC(004D96) {
    sor3_letter_end(in->a[0]);
    return true;
}
