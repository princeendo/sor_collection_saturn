/*
 * $018A90 sor1_bonus_line_2: no argument, no result. No route runs it: captured at $018A02.
 *
 * @capture-at 018A02
 * @mutant s/sor1_line_send(0x018A7Eu)/sor1_line_send(0x018A7Au)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_bonus_line_2();
    return true;
}

SOR1_PARITY_ENTRY(0x018A90u, call, "sor1_bonus_line_2", 0u)
