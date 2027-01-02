/*
 * @try A2.l=FF0000..FF07C0/100 D6.w=0..FF/55
 * @try D1.l=40000003
 * @mutant block += 0x20u => block += 2u
 * @mutant i < 19u => i < 18u
 */
#include "sor3_b017.h"
#include "sor3_spec.h"

SOR3_SPEC(03355E) {
    sor3_column_blocks(in->d[1], in->a[2], in->a[6], (uint16_t)in->d[6]);
    return true;
}
