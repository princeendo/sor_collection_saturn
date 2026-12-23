/*
 * $011774 sor1_score_cells_1: no argument; no result.
 *
 * @sweep FFFF00 0 0 --set8 FFFF09 12 --set8 FFFF0A 34 --set8 FFFF0B 56
 * @mutant s/cells(0xFFFFB800u)/cells(0xFFFFB880u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_score_cells_1();
    return true;
}

SOR1_PARITY_ENTRY(0x011774u, call, "sor1_score_cells_1", 0u)
