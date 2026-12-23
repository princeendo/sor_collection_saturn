/*
 * $010F30 sor1_tile_rows_send4: the list A3, the tiles A4, the last row D7. No result.
 *
 * @mutant s/tiles, last, 3u/tiles, last, 2u/
 * @mutant s/tiles, last, 3u/tiles, 0u, 3u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_tile_rows_send4(in->a[3], in->a[4], (uint16_t)in->d[7]);
    return true;
}

SOR1_PARITY_ENTRY(0x010F30u, call, "sor1_tile_rows_send4", 0u)
