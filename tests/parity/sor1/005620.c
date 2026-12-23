/*
 * $005620 sor1_panel_cells_off_1: no argument, no result.
 *
 * @mutant s/0xFF600Au/0xFF600Cu/
 * @mutant s/row + 0x50u/row + 0x60u/
 * @mutant s/^    sor1_fill36(row, 0x06D706D7u);/    ;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_panel_cells_off_1();
    return true;
}

SOR1_PARITY_ENTRY(0x005620u, call, "sor1_panel_cells_off_1", 0u)
