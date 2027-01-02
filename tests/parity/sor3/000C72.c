/*
 * @returns D5
 * @mutant i <= columns => i < columns
 * @mutant command += NEXT_ROW => command += 2u
 */
#include "sor3_b002.h"
#include "sor3_spec.h"

SOR3_SPEC(000C72) {
    return sor3_cells_fill((uint16_t)in->d[4], in->d[5], (uint16_t)in->d[6], (uint16_t)in->d[7]) == ref->end.d[5];
}
