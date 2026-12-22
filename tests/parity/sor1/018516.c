/*
 * $018516 sor1_digits_cells: the address of the byte A6, the cells A4, the cell of 0 D6. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD900 97 --setreg A6 FFD900 --setreg A4 FF8040
 * @sweep FFFF00 0 0 --set8 FFD900 08 --setreg A6 FFD900 --setreg A4 FF8040 --setreg D6 47DB
 * @mutant s/w16(to, (uint16_t)((digits >> 4)/w16(to, (uint16_t)((digits >> 3)/
 * @mutant s/w16(to + 2u, (uint16_t)((digits \& 0x0Fu)/w16(to + 2u, (uint16_t)((digits \& 7u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_digits_cells(sor1_r8(in->a[6]), in->a[4], (uint16_t)in->d[6]);
    return true;
}

SOR1_PARITY_ENTRY(0x018516u, call, "sor1_digits_cells", 0u)
