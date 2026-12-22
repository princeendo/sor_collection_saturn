/*
 * $018532 sor1_line_queue: the text A1; the end of its cells A4.
 *
 * @mutant s/0x00160000u/0x00170000u/
 * @mutant s/0x07C0u + palette/0x07C1u + palette/
 * @mutant s/== 0xFFu) break/== 0u) break/
 * @mutant s/0xFFFB4Cu) + 2u/0xFFFB4Cu) + 1u/
 * @mutant s/0xFFFA4Fu, 1u/0xFFFA4Fu, 2u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_line_queue(in->a[1], 0x2000u) == (ref->end.a[4] & 0xFFFFFFu);
}

SOR1_PARITY_ENTRY(0x018532u, call, "sor1_line_queue", 0u)
