/*
 * $00563E sor1_panel_cells_off_2: no argument, no result.
 *
 * @mutant s/0xFF6032u/0xFF6034u/
 * @mutant s/row + 0x50u, 0x06D706D7u/row + 0x50u, 0x06D606D7u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_panel_cells_off_2();
    return true;
}

SOR1_PARITY_ENTRY(0x00563Eu, call, "sor1_panel_cells_off_2", 0u)
