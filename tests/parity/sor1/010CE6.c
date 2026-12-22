/*
 * $010CE6 sor1_digit_cells: the cells A1, the digit D0, cell 0 D6.
 *
 * @mutant s/0x50u, (uint16_t)(cell + 1u)/0x50u, cell/
 * @mutant s/digit \* 2u/digit * 1u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_digit_cells(in->a[1], (uint16_t)in->d[0], (uint16_t)in->d[6]);
    return true;
}

SOR1_PARITY_ENTRY(0x010CE6u, call, "sor1_digit_cells", 0u)
