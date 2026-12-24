/*
 * $00B0FE sor1_piece_off_x: X D0; Z, D5 and A2 are the answer.
 *
 * @sweep FFFF00 0 0 --setreg D0 0060
 * @sweep FFFF00 0 0 --setreg D0 01E0
 * @sweep FFFF00 0 0 --setreg D0 005F
 * @mutant s/x >= 0x60u/x > 0x60u/
 * @mutant s/x < 0x1E0u/x <= 0x1E0u/
 * @mutant s/0xFFFA02u) - 1u/0xFFFA02u) - 2u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const bool off = sor1_piece_off_x((uint16_t)in->d[0]);
    return off == ((ref->end.sr & 4u) == 0u) && ref->end.a[2] == in->a[2] - (off ? 6u : 0u) &&
           ref->end.d[5] == (off ? 0xFFFFFFFFu : 0u);
}

SOR1_PARITY_ENTRY(0x00B0FEu, call, "sor1_piece_off_x", 0u)
