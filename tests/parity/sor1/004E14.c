/*
 * $004E14 sor1_panel_counts: the object A0. No result.
 *
 * @sweep FFFF20 0 0 --set8 FFFF20 10 --set8 FFFF21 0F --set8 FFFF23 0F --set8 FFFF24 10
 * @sweep FFFF20 0 0 --set8 FFFF20 03 --set8 FFFF21 02 --set8 FFFF23 01 --set8 FFFF24 04
 * @mutant s/< 0x10u/< 0x0Fu/
 * @mutant s/0xFF603Au/0xFF603Cu/
 * @mutant s/0x50u, (uint16_t)(cell + 1u/0x50u, (uint16_t)(cell + 2u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_panel_counts(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x004E14u, call, "sor1_panel_counts", 0u)
