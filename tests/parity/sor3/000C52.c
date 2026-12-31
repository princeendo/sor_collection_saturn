/*
 * @returns D5
 * @mutant 2u * n, command => n, command
 * @mutant row <= rows => row < rows
 */
#include "sor3_b002.h"
#include "sor3_spec.h"

SOR3_SPEC(000C52) {
    return sor3_cells_rows(in->a[6], in->d[5], (uint16_t)in->d[6], (uint16_t)in->d[7]) == ref->end.d[5];
}
