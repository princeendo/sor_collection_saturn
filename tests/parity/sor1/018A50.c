/*
 * $018A50 sor1_line_send: the list A4; the rest of it A4. No route runs it: captured at $018A52.
 *
 * @capture-at 018A52
 * @sweep FFFF00 0 0  --setreg A4 18A6A
 * @sweep FFFF00 0 0  --setreg A4 18A7A
 * @sweep FFFF00 0 0  --setreg A4 18A7E
 * @mutant s/sor1_lines_send(list, 0u)/sor1_lines_send(list, 1u)/
 * @mutant s/sor1_lines_send(list, 0u)/sor1_lines_send(list + 4u, 0u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_line_send(in->a[4]) == (ref->end.a[4] & 0xFFFFFFu);
}

SOR1_PARITY_ENTRY(0x018A50u, call, "sor1_line_send", 0u)
