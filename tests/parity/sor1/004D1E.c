/*
 * $004D1E sor1_panel_cells: the list A3, the cells A2; the end A2.
 *
 * @mutant s/add + cell/cell/
 * @mutant s/2u)) + 1u;$/2u));/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return (sor1_panel_cells(in->a[3], in->a[2]) & 0xFFFFFFu) == (ref->end.a[2] & 0xFFFFFFu);
}

SOR1_PARITY_ENTRY(0x004D1Eu, call, "sor1_panel_cells", 0u)
