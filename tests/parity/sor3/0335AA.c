/*
 * @returns A1
 * @try FF8829.b=0..1 D5.w=0..FFFF/3333
 * @mutant + add + 1u => + add
 */
#include "sor3_b017.h"
#include "sor3_spec.h"

SOR3_SPEC(0335AA) {
    return sor3_line_cells(in->d[1], in->a[1], (uint16_t)in->d[5]) == ref->end.a[1];
}
