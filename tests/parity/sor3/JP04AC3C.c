/*
 * @try D6.w=0..2 D5.w=?
 * @mutant + 4u => + 2u
 * @mutant i <= count => i < count
 */
#include "sor3_b021.h"
#include "sor3_spec.h"

SOR3_SPEC(JP04AC3C) {
    (void)ref;
    sor3_text_cells_jp04AC3C(in->d[7], (uint16_t)in->d[5], (uint16_t)in->d[6]);
    return true;
}
