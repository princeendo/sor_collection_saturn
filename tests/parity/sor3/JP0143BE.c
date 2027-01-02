/*
 * @try D7.w=0..3 D6.w=0..2 D4.w=89AB
 * @mutant row <= rows => row < rows
 * @mutant += NEXT_ROW => += NEXT_ROW / 2
 */
#include "sor3_b008.h"
#include "sor3_spec.h"

SOR3_SPEC(JP0143BE) {
    sor3_jp_fill_143be((uint16_t)in->d[4], in->d[5], (uint16_t)in->d[6], (uint16_t)in->d[7]);
    return true;
}
