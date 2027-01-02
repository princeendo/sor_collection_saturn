/*
 * @returns A6
 * @try D1.w=8123
 * @try D1.w=FFFF D6.w=0 D7.w=0..1
 * @mutant row <= rows => row < rows
 * @mutant i) + add => i)
 * @mutant n = columns + 1u => n = columns
 */
#include "sor3_b002.h"
#include "sor3_spec.h"

SOR3_SPEC(000C92) {
    return sor3_cells_add(in->a[6], in->d[5], (uint16_t)in->d[6], (uint16_t)in->d[7], (uint16_t)in->d[1]) == ref->end.a[6];
}
