/*
 * $01852C sor1_line_queue_2: the text A1; the end of its cells A4.
 *
 * @mutant s/text, 0x4000u/text, 0x2000u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_line_queue_2(in->a[1]) == (ref->end.a[4] & 0xFFFFFFu);
}

SOR1_PARITY_ENTRY(0x01852Cu, call, "sor1_line_queue_2", 0u)
