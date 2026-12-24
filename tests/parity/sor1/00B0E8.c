/*
 * $00B0E8 sor1_piece_off_y: Y D0; Z, D5 and A1 are the answer.
 *
 * @sweep FFFF00 0 0 --setreg D0 0060
 * @sweep FFFF00 0 0 --setreg D0 0180
 * @sweep FFFF00 0 0 --setreg D0 005F
 * @mutant s/y >= 0x180u/y > 0x180u/
 * @mutant s/y < 0x60u/y <= 0x60u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const bool off = sor1_piece_off_y((uint16_t)in->d[0]);
    return off == ((ref->end.sr & 4u) == 0u) && ref->end.a[1] == in->a[1] + (off ? 4u : 0u) &&
           ref->end.d[5] == (off ? 0xFFFFFFFFu : 0u);
}

SOR1_PARITY_ENTRY(0x00B0E8u, call, "sor1_piece_off_y", 0u)
