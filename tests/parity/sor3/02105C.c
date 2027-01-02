/*
 * @returns A2 C
 * @try FFE700.w=0..1 FFE780.w=0..1 FFE800.w=0..1
 * @try FFE700.w=1 FFE780.w=8000 FFE800.w=100 FFE880.w=0..1 FFE900.w=0..1 FFE980.w=0..1
 * @try FFE700.w=1 FFE780.w=1 FFE800.w=1 FFE880.w=1 FFE900.w=1 FFE980.w=0 FFE990.w=5 FFE9B8.l=? FFE9BC.l=? FFE9D0.l=? FFE9D4.l=?
 * @mutant slot < 0xFFFFEA00u => slot < 0xFFFFE980u
 * @mutant 0x89, 0x1F => 0x89
 */
#include "sor3_b012.h"
#include "sor3_spec.h"

SOR3_SPEC(02105C) {
    const uint32_t slot = sor3_slot_2105c();
    return slot == 0u ? sor3_flag(ref, 'C') : !sor3_flag(ref, 'C') && slot == ref->end.a[2];
}
