/*
 * $011090 sor1_bar_tile_plain: the row D1; A2 is the data port.
 *
 * @mutant s/value, 0x07u/value, 0x0Fu/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_bar_tile_plain(in->d[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x011090u, call, "sor1_bar_tile_plain", 0u)
