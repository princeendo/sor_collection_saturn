/*
 * @try D1.b=0..1 D0.b=0..1C
 * @returns D1.b D5
 * @mutant letter == 0x1Cu => letter == 0x1Bu
 * @try D1.b=0..1 D0.b=1..3 D2.w=100
 * @mutant + FONT_CELL + cell); => + FONT_CELL);
 */
#include "sor3_b022.h"
#include "sor3_spec.h"

SOR3_SPEC(04CB28) {
    uint8_t ended = (uint8_t)in->d[1];
    return sor3_name_letter((uint8_t)in->d[0], &ended, in->a[6], in->d[5], (uint16_t)in->d[2]) == ref->end.d[5] &&
    ended == (uint8_t)ref->end.d[1];
}
