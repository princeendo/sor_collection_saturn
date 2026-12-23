/*
 * $00BAFE sor1_cell_send: the VRAM place D0, the cell D1. No result.
 *
 * @sweep FFFF00 0 0  --setreg D0 1234C52A --setreg D1 4321
 * @sweep FFFF00 0 0  --setreg D0 7FFE --setreg D1 1
 * @mutant s/place >> 14 \& 0xFFFFu/place >> 14 \& 3u/
 * @mutant s/0x3FFFu)) << 16/0x1FFFu)) << 16/
 * @mutant s/place >> 14/place >> 13/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_cell_send(in->d[0], (uint16_t)in->d[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x00BAFEu, call, "sor1_cell_send", 0u)
