/*
 * $010F32 sor1_tile_rows_send: the list A3, the tiles A4, the last row D7, the last tile D6. No result.
 *
 * @sweep FFFF00 0 0  --setreg D6 1 --setreg D7 2
 * @sweep FFFF00 0 0  --setreg D6 3 --setreg D7 1
 * @mutant s/i <= last; i++/i < last; i++/
 * @mutant s/j <= last_tile/j < last_tile/
 * @mutant s/0x06EE52u/0x06EE56u/
 * @mutant s/names\[j\] \* 32u/names[j] * 16u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_tile_rows_send(in->a[3], in->a[4], (uint16_t)in->d[7], (uint16_t)in->d[6]);
    return true;
}

SOR1_PARITY_ENTRY(0x010F32u, call, "sor1_tile_rows_send", 0u)
