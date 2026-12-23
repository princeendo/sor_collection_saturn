/*
 * $0089BC sor1_letters_wait_start: no argument, no result.
 *
 * @mutant s/0x28u/0x29u/
 * @mutant s/^    add_word(STEP, 2u);/    ;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_letters_wait_start();
    return true;
}

SOR1_PARITY_ENTRY(0x0089BCu, call, "sor1_letters_wait_start", 0u)
