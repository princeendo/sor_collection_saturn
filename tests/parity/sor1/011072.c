/*
 * $011072 sor1_bar_tile: the slot A3, the source A1; A2 is the data port.
 *
 * @mutant s/0xC1u/0x83u/
 * @mutant s/sor1_w32(slot, 0u)/(void)slot/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_bar_tile(in->a[3], in->a[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x011072u, call, "sor1_bar_tile", 0u)
