/*
 * @returns C
 * @try A0+D8.l=FFFFE000 FFE000.w=5..B
 * @try A0+D8.l=FFFFE000 FFE000.w=4F..55
 * @try A0+D8.l=0
 * @try A0+D8.l=FFFFE000 FFE000.w=8006
 * @mutant now == 8u => now == 9u
 * @mutant now == 0x54u => now == 0x56u
 */
#include "sor3_b015.h"
#include "sor3_spec.h"

SOR3_SPEC(028F4A) {
    return sor3_target_down_28f4a(in->a[0]) == sor3_flag(ref, 'C');
}
