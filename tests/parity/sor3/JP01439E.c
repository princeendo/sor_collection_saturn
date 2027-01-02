/*
 * @try D7.w=0..3 D6.w=0..2
 * @mutant row <= rows => row < rows
 * @mutant += NEXT_ROW => += NEXT_ROW / 2
 */
#include "sor3_b008.h"
#include "sor3_spec.h"

SOR3_SPEC(JP01439E) {
    sor3_jp_rows_1439e(in->a[6], in->d[5], (uint16_t)in->d[6], (uint16_t)in->d[7]);
    return true;
}
