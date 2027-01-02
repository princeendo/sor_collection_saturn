/*
 * @returns A2 A6
 * @try D6.w=0..FFFF/F0F D7.w=0
 * @try D6.w=F8 D7.w=0..3FF/111
 * @try D6.w=107 D7.w=1F8
 * @mutant >> 8) << 5 => >> 8) << 4
 * @mutant x >> 3 => x >> 2
 */
#include "sor3_b017.h"
#include "sor3_spec.h"

SOR3_SPEC(03345C) {
    uint32_t block = in->a[6];
    return sor3_block_cell((uint16_t)in->d[6], (uint16_t)in->d[7], &block) == ref->end.a[2] && block == ref->end.a[6];
}
