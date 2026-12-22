/*
 * $01108E sor1_bar_tile_from: the address A1 of the value; it is sent to A2, the VDP. No result.
 *
 * @mutant s/sor1_data(source, 4u)))/sor1_data(source, 4u)) + 1u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_bar_tile_from(in->a[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x01108Eu, call, "sor1_bar_tile_from", 0u)
