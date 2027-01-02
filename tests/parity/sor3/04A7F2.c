/*
 * @try D7.w=0..1 D6.w=0..1 D5.l=?
 * @mutant 0x100u << 16 => 0x80u << 16
 * @mutant i <= columns => i < columns
 * @mutant row <= rows => row < rows
 */
#include "sor3_b021.h"
#include "sor3_spec.h"

SOR3_SPEC(04A7F2) {
    (void)ref;
    sor3_cells_block_04A7F2(in->d[5], in->a[6], (uint16_t)in->d[7], (uint16_t)in->d[6]);
    return true;
}
