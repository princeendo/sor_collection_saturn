/*
 * @try D1.w=FFFE D2.w=0..2 D3.w=0..2
 * @try D4.w=FF80 D2.w=0 D3.w=1
 * @mutant row <= rows => row < rows
 * @mutant column <= columns => column < columns
 * @mutant cell++ => ++cell
 * @mutant + 0x80u => + 0x82u
 */
#include "sor3_b024.h"
#include "sor3_spec.h"

SOR3_SPEC(0057DE) {
    sor3_cells_block_0057de((uint16_t)in->d[4], (uint16_t)in->d[1], (uint16_t)in->d[2], (uint16_t)in->d[3]);
    return true;
}
