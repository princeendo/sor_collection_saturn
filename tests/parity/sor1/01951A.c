/*
 * $01951A sor1_row_add: the queue A3, the place D2, the plane A1, the map A5; the end A3.
 *
 * @mutant s/queue + 2u, 31u/queue + 2u, 32u/
 * @mutant s/i < 32u/i < 31u/
 * @mutant s/queue + 0x80u/queue + 0x7Cu/
 * @mutant s/cells + 4)/cells + 2)/
 * @mutant s/ 8u, 8u/ 4u, 8u/
 * @mutant s/w16(queue, place/w16(queue, 0u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return (sor1_row_add(in->a[3], (uint16_t)in->d[2], in->a[1], in->a[5]) & 0xFFFFFFu) == (ref->end.a[3] & 0xFFFFFFu);
}

SOR1_PARITY_ENTRY(0x01951Au, call, "sor1_row_add", 0u)
