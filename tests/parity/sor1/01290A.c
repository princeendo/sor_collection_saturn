/*
 * $01290A sor1_text_send: the text A6, the command D7, the cell base D5, the last cell D6;
 * callers go on from A6.
 *
 * @sweep FFFF00 0 0 --setreg D5 00008123
 * @mutant s/cells\[i\] + add/cells[i]/
 * @mutant s/text + last + 1u/text + last/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_text_send(in->a[6], in->d[7], (uint16_t)in->d[5], in->d[6] & 0xFFFFu) == ref->end.a[6];
}

SOR1_PARITY_ENTRY(0x01290Au, call, "sor1_text_send", 0u)
