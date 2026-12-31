/*
 * @try FFF705.b=0..FF
 * @returns D0.w D1.w
 * @mutant *button = 6u => *button = 4u
 * @mutant *column + 2u => *column + 1u
 * @mutant (fresh & b->on) => (fresh & 0xFFu)
 */
#include "sor3_b022.h"
#include "sor3_spec.h"

SOR3_SPEC(04C720) {
    uint16_t column = (uint16_t)in->d[1], button = 0xFFFFu;
    const unsigned leave = sor3_name_buttons(&column, &button);
    if (leave != sor3_spec_dropped()) return false;
    return leave != 0u || (column == (uint16_t)ref->end.d[1] && button == (uint16_t)ref->end.d[0]);
}
