/*
 * $018A52 sor1_lines_send: the list A4, its lines less one D6; the rest of the list A4.
 *
 * @sweep FFFF00 0 0  --setreg A4 18A6A --setreg D6 5
 * @mutant s/i <= last; i++, list/i < last; i++, list/
 * @mutant s/22u, 0u, 0x27C0u/21u, 0u, 0x27C0u/
 * @mutant s/0x27C0u);/0x27C1u);/
 * @mutant s/line + 4u, sor1/line + 5u, sor1/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_lines_send(in->a[4], in->d[6] & 0xFFFFu) == ref->end.a[4];
}

SOR1_PARITY_ENTRY(0x018A52u, call, "sor1_lines_send", 0u)
